package com.mochi.companion.data

import android.content.ComponentName
import android.content.Context
import android.content.Intent
import android.media.MediaMetadata
import android.media.session.MediaController
import android.media.session.MediaSessionManager
import android.media.session.PlaybackState
import android.provider.Settings
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.Job
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.cancel
import kotlinx.coroutines.delay
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.launch
import android.service.notification.NotificationListenerService
import java.net.URLEncoder

/**
 * Event-driven, zero-polling Song Sniffer using Android's MediaSessionManager.
 * Fires only when Spotify / YouTube Music / Apple Music / etc. starts, changes track, or pauses.
 * Works with screen locked and over both LAN HTTP and one-shot TLS MQTT Cloud.
 */
class MochiMediaListenerService : NotificationListenerService() {
    private val serviceScope = CoroutineScope(SupervisorJob() + Dispatchers.IO)
    private val httpClient = MochiClient()
    private val activeCallbacks = mutableMapOf<MediaController.Callback, MediaController>()
    private var mediaManager: MediaSessionManager? = null
    private var debounceJob: Job? = null
    private var lastSentPlaying: Boolean? = null
    private var lastSentTitle: String = ""

    private val sessionsListener = MediaSessionManager.OnActiveSessionsChangedListener { controllers ->
        attachControllers(controllers.orEmpty())
        evaluatePlaybackState(controllers.orEmpty())
    }

    override fun onListenerConnected() {
        super.onListenerConnected()
        runCatching {
            val mgr = getSystemService(Context.MEDIA_SESSION_SERVICE) as MediaSessionManager
            mediaManager = mgr
            val comp = ComponentName(this, MochiMediaListenerService::class.java)
            mgr.addOnActiveSessionsChangedListener(sessionsListener, comp)
            val current = mgr.getActiveSessions(comp)
            attachControllers(current)
            evaluatePlaybackState(current)
        }
    }

    override fun onListenerDisconnected() {
        super.onListenerDisconnected()
        detachAll()
        _currentTrackLabel.value = null
    }

    override fun onDestroy() {
        super.onDestroy()
        detachAll()
        serviceScope.cancel()
    }

    private fun detachAll() {
        runCatching { mediaManager?.removeOnActiveSessionsChangedListener(sessionsListener) }
        activeCallbacks.forEach { (cb, ctrl) ->
            runCatching { ctrl.unregisterCallback(cb) }
        }
        activeCallbacks.clear()
        debounceJob?.cancel()
    }

    private fun attachControllers(controllers: List<MediaController>) {
        activeCallbacks.forEach { (cb, ctrl) ->
            runCatching { ctrl.unregisterCallback(cb) }
        }
        activeCallbacks.clear()
        controllers.forEach { ctrl ->
            val cb = object : MediaController.Callback() {
                override fun onPlaybackStateChanged(state: PlaybackState?) {
                    evaluateCurrentSessions()
                }

                override fun onMetadataChanged(metadata: MediaMetadata?) {
                    evaluateCurrentSessions()
                }
            }
            runCatching {
                ctrl.registerCallback(cb)
                activeCallbacks[cb] = ctrl
            }
        }
    }

    private fun evaluateCurrentSessions() {
        val mgr = mediaManager ?: return
        val comp = ComponentName(this, MochiMediaListenerService::class.java)
        val current = runCatching { mgr.getActiveSessions(comp) }.getOrNull().orEmpty()
        evaluatePlaybackState(current)
    }

    private fun evaluatePlaybackState(controllers: List<MediaController>) {
        val playingCtrl = controllers.firstOrNull { ctrl ->
            ctrl.playbackState?.state == PlaybackState.STATE_PLAYING
        }
        val isPlaying = playingCtrl != null
        val rawTitle = playingCtrl?.metadata?.getString(MediaMetadata.METADATA_KEY_TITLE)?.trim().orEmpty()
        val safeTitle = rawTitle.replace(Regex("[^\\x20-\\x7E]"), "").take(20).trim()

        _currentTrackLabel.value = if (isPlaying) safeTitle.ifEmpty { "Playing audio" } else null

        val prefs = AppPrefs(this)
        if (!prefs.karaokeSnifferEnabled) return
        if (lastSentPlaying == isPlaying && (!isPlaying || lastSentTitle == safeTitle)) return

        debounceJob?.cancel()
        debounceJob = serviceScope.launch {
            delay(450L)
            if (!AppPrefs(this@MochiMediaListenerService).karaokeSnifferEnabled) return@launch
            lastSentPlaying = isPlaying
            lastSentTitle = safeTitle
            dispatchKaraoke(prefs, isPlaying, safeTitle)
        }
    }

    private suspend fun dispatchKaraoke(prefs: AppPrefs, isPlaying: Boolean, title: String) {
        val params = mutableMapOf(
            "type" to "karaoke",
            "on" to if (isPlaying) "1" else "0"
        )
        if (isPlaying && title.isNotEmpty()) {
            params["title"] = title
        }

        val cloud = prefs.cloudConfig
        val tryLanFirst = !(cloud.enabled && cloud.forceCloud)
        var sent = false
        if (tryLanFirst) {
            sent = httpClient.postForm(prefs.host, "/api/action", params).isSuccess
        }
        if (!sent && cloud.enabled) {
            val encodedTitle = if (isPlaying && title.isNotEmpty()) {
                "&title=${URLEncoder.encode(title, "UTF-8")}"
            } else {
                ""
            }
            MochiCloudClient.publishOneShot(
                cloud,
                "action?type=karaoke&on=${if (isPlaying) "1" else "0"}$encodedTitle"
            )
        }
    }

    companion object {
        private val _currentTrackLabel = MutableStateFlow<String?>(null)
        val currentTrackLabel: StateFlow<String?> = _currentTrackLabel

        fun isPermissionGranted(context: Context): Boolean {
            val enabled = Settings.Secure.getString(
                context.contentResolver,
                "enabled_notification_listeners"
            ).orEmpty()
            return enabled.contains(context.packageName)
        }

        fun openNotificationAccessSettings(context: Context) {
            val intent = Intent(Settings.ACTION_NOTIFICATION_LISTENER_SETTINGS).apply {
                addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
            }
            context.startActivity(intent)
        }
    }
}
