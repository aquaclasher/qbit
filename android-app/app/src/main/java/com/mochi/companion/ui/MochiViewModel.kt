package com.mochi.companion.ui

import android.app.Application
import android.content.Intent
import android.graphics.Bitmap
import android.graphics.ImageDecoder
import android.net.Uri
import android.os.Build
import android.provider.MediaStore
import android.view.InputDevice
import androidx.documentfile.provider.DocumentFile
import com.mochi.companion.data.PhoneTiltController
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableFloatStateOf
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import androidx.lifecycle.AndroidViewModel
import androidx.lifecycle.viewModelScope
import com.mochi.companion.data.AppPrefs
import com.mochi.companion.data.CloudConfig
import com.mochi.companion.data.DiscoveredDevice
import com.mochi.companion.data.GitHubUpdater
import com.mochi.companion.data.MochiClient
import com.mochi.companion.data.MochiCloudClient
import com.mochi.companion.data.MochiDiscovery
import com.mochi.companion.data.MochiMediaListenerService
import com.mochi.companion.data.MochiStatus
import com.mochi.companion.data.OledTint
import com.mochi.companion.data.ReleaseInfo
import com.mochi.companion.data.ScannedWifiNetwork
import com.mochi.companion.data.TransportMode
import com.mochi.companion.data.VaultItem
import com.mochi.companion.data.VaultItemType
import com.mochi.companion.data.VaultStorage
import com.mochi.companion.data.parseMochiStatusJson
import com.mochi.companion.imaging.ConvertParams
import com.mochi.companion.imaging.ImagePreset
import com.mochi.companion.imaging.MediaFrameExtractor
import com.mochi.companion.imaging.OledAlgo
import com.mochi.companion.imaging.OledImageConverter
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.Job
import kotlinx.coroutines.cancelAndJoin
import kotlinx.coroutines.delay
import org.json.JSONObject
import kotlinx.coroutines.isActive
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext
import java.net.URLEncoder
import java.util.Locale

class MochiViewModel(app: Application) : AndroidViewModel(app) {
    private val prefs = AppPrefs(app)
    private val client = MochiClient()
    private val discovery = MochiDiscovery(app)
    private val vault = VaultStorage(app)
    private val updater = GitHubUpdater()

    var host by mutableStateOf(prefs.host)
        private set
    var savedHosts by mutableStateOf(prefs.getSavedHosts())
        private set
    var transportMode by mutableStateOf(TransportMode.OFFLINE)
        private set
    var connected by mutableStateOf(false)
        private set
    var cloudConfig by mutableStateOf(prefs.cloudConfig)
        private set
    var cloudBrokerConnected by mutableStateOf(false)
        private set
    var cloudBotOnline by mutableStateOf(false)
        private set
    var cloudStateLabel by mutableStateOf(
        if (prefs.cloudConfig.enabled) "Ready" else "Disabled"
    )
        private set
    var latencyMs by mutableIntStateOf(-1)
        private set
    var statsForNerds by mutableStateOf(prefs.statsForNerds)
        private set
    var showSplash by mutableStateOf(prefs.showSplash)
        private set
    var showOledPreview by mutableStateOf(prefs.showOledPreview)
        private set
    var karaokeSnifferEnabled by mutableStateOf(prefs.karaokeSnifferEnabled)
        private set
    var liveGazeX by mutableFloatStateOf(0f)
        private set
    var liveGazeY by mutableFloatStateOf(0f)
        private set
    var status by mutableStateOf(MochiStatus())
        private set
    var discoveredDevices by mutableStateOf<List<DiscoveredDevice>>(emptyList())
        private set
    var isDiscovering by mutableStateOf(false)
        private set
    var toastMessage by mutableStateOf<String?>(null)
        private set
    var oledTint by mutableStateOf(prefs.oledTint)
        private set

    // Image Studio state
    var hasSourceImage by mutableStateOf(false)
        private set
    private var sourceBitmap: Bitmap? = null
    var convertParams by mutableStateOf(ConvertParams())
        private set
    var currentFrame by mutableStateOf(OledImageConverter.blankFrame())
        private set
    var frameRev by mutableIntStateOf(0)
        private set
    private val undoStack = ArrayDeque<ByteArray>()
    private val redoStack = ArrayDeque<ByteArray>()
    var canUndo by mutableStateOf(false)
        private set
    var canRedo by mutableStateOf(false)
        private set

    // Network loss & reachable Vault folder + Multi-SSID state
    private val httpPollHistory = ArrayDeque<Boolean>()
    var httpLossPct by mutableFloatStateOf(0f)
        private set
    var httpFailedCount by mutableIntStateOf(0)
        private set
    var httpSampleCount by mutableIntStateOf(0)
        private set
    var vaultFolderLabel by mutableStateOf(prefs.vaultFolderLabel)
        private set
    var isCustomVaultLinked by mutableStateOf(vault.isUsingCustomFolder())
        private set
    var savedWifiSsids by mutableStateOf<List<String>>(emptyList())
        private set
    var activeWifiSsid by mutableStateOf("")
        private set
    var scannedWifiNetworks by mutableStateOf<List<ScannedWifiNetwork>>(emptyList())
        private set
    var isScanningWifi by mutableStateOf(false)
        private set

    // Fresh-Start Onboarding & Zero-Touch Cloud Claim state
    var showOnboardingWizard by mutableStateOf(!prefs.onboardingDone)
        private set
    var pendingClaimDeviceId by mutableStateOf(prefs.pendingClaimDeviceId)
        private set
    var pendingClaimCode by mutableStateOf(prefs.pendingClaimCode)
        private set
    var pendingClaimBroker by mutableStateOf(prefs.pendingClaimBroker)
        private set
    var isProbingOnboarding by mutableStateOf(false)
        private set
    var isClaimingCloud by mutableStateOf(false)
        private set
    var claimErrorMessage by mutableStateOf<String?>(null)
        private set
    var claimSuccessUser by mutableStateOf<String?>(null)
        private set

    // Phone IMU Tilt & Gamepad controller state
    private val phoneTiltController = PhoneTiltController(app) { x, y -> onPhoneTiltSample(x, y) }
    var phoneTiltEnabled by mutableStateOf(false)
        private set
    var phoneTiltSensitivity by mutableFloatStateOf(1.15f)
        private set
    var phoneTiltX by mutableFloatStateOf(0f)
        private set
    var phoneTiltY by mutableFloatStateOf(0f)
        private set
    val phoneTiltAvailable: Boolean get() = phoneTiltController.isAvailable

    var gamepadEnabled by mutableStateOf(false)
        private set
    var connectedGamepadName by mutableStateOf<String?>(null)
        private set

    private var lastControlX = 0f
    private var lastControlY = 0f

    // Video / GIF Streamer & Vault state
    private var sourceVideoFrames: List<Bitmap> = emptyList()
    private var vaultClipFrames: List<ByteArray> = emptyList()
    var activeClipFrameCount by mutableIntStateOf(0)
        private set
    var activeStreamPreviewFrame by mutableStateOf(OledImageConverter.blankFrame())
        private set
    var streamPreviewRev by mutableIntStateOf(0)
        private set
    var clipFps by mutableIntStateOf(12)
        private set
    var streamAlgo by mutableStateOf(OledAlgo.BAYER_4X4)
        private set
    var streamLoop by mutableStateOf(true)
        private set
    var trimStart by mutableFloatStateOf(0f)
        private set
    var trimEnd by mutableFloatStateOf(1f)
        private set
    var isExtracting by mutableStateOf(false)
        private set
    var extractProgress by mutableFloatStateOf(0f)
        private set
    var isStreaming by mutableStateOf(false)
        private set
    var streamPreviewIndex by mutableIntStateOf(0)
        private set
    var streamConvertParams by mutableStateOf(
        ConvertParams(
            algo = OledAlgo.BAYER_4X4,
            fitCover = true,
            contrast = 1.22f,
            sharpen = 0.40f,
            localContrast = 0.30f,
            despeckle = false
        )
    )
        private set
    var streamTrimFpsDirty by mutableStateOf(false)
        private set
    var vaultItems by mutableStateOf(vault.loadAll())
        private set
    private var lastMediaUri: Uri? = null

    // GitHub Updater & OTA state
    var githubRepo by mutableStateOf(prefs.githubRepo)
        private set
    var autoCheckUpdates by mutableStateOf(prefs.autoCheckUpdates)
        private set
    var isCheckingUpdate by mutableStateOf(false)
        private set
    var releaseInfo by mutableStateOf<ReleaseInfo?>(null)
        private set
    var updateProgress by mutableFloatStateOf(-1f)
        private set
    var updateStatusText by mutableStateOf("Idle")
        private set

    private var streamJob: Job? = null
    private var previewTickJob: Job? = null
    private var reprocessJob: Job? = null
    private var streamPreviewJob: Job? = null
    private var consecutivePollFailures = 0
    private var lanOnline = false
    private var cloudPulledFromLan = false
    private var isAppForeground = true
    private var lastGazeSentMs = 0L
    private var pendingCloudPingMs = 0L
    private var lastCloudPingSentMs = 0L

    private val cloudClient = MochiCloudClient(
        onBrokerStateChanged = { brokerOk, detail ->
            val wasOk = cloudBrokerConnected
            cloudBrokerConnected = brokerOk
            cloudStateLabel = if (brokerOk && cloudBotOnline) "Online via Cloud" else detail
            updateTransportSelection()
            if (brokerOk && !wasOk) {
                measureCloudLatency()
            }
        },
        onBotOnlineChanged = { botOnline ->
            cloudBotOnline = botOnline
            cloudStateLabel = when {
                !cloudBrokerConnected -> cloudStateLabel
                botOnline -> "Online via Cloud"
                else -> "Broker OK • Bot Offline"
            }
            updateTransportSelection()
        },
        onStatusJson = { json ->
            runCatching { parseMochiStatusJson(json) }.onSuccess { st ->
                status = st
                if (pendingCloudPingMs > 0L) {
                    val rtt = (System.currentTimeMillis() - pendingCloudPingMs).toInt()
                    if (rtt in 1..15000) latencyMs = rtt
                    pendingCloudPingMs = 0L
                }
                updateTransportSelection()
            }
        }
    )

    init {
        ensureCloudRunning()
        startStatusPolling()
        startPreviewTicker()
        if (autoCheckUpdates && githubRepo.isNotBlank()) {
            checkForUpdates(silent = true)
        }
    }

    fun toggleStatsForNerds(enabled: Boolean) {
        statsForNerds = enabled
        prefs.statsForNerds = enabled
    }

    fun toggleShowSplash(enabled: Boolean) {
        showSplash = enabled
        prefs.showSplash = enabled
    }

    fun toggleOledPreview(enabled: Boolean) {
        showOledPreview = enabled
        prefs.showOledPreview = enabled
    }

    fun toggleKaraokeSniffer(enabled: Boolean) {
        karaokeSnifferEnabled = enabled
        prefs.karaokeSnifferEnabled = enabled
        if (enabled && !hasNotificationAccess()) {
            showToast("Grant Notification Access for auto song detection")
        }
    }

    fun toggleKaraoke(on: Boolean, title: String? = null) {
        val params = mutableMapOf("type" to "karaoke", "on" to if (on) "1" else "0")
        if (on && !title.isNullOrBlank()) params["title"] = title.take(20)
        firePost("/api/action", params)
    }

    fun replayTutorial() =
        firePost("/api/action", mapOf("type" to "tutorial"), "Replaying QBit intro!")

    fun armFirstBootIntro() =
        firePost("/api/action", mapOf("type" to "tutorial", "arm" to "1"), "Armed New User Experience for next power-on!")

    fun completeOnboarding() {
        prefs.onboardingDone = true
        showOnboardingWizard = false
        claimErrorMessage = null
    }

    fun replayAppOnboarding() {
        claimErrorMessage = null
        claimSuccessUser = null
        showOnboardingWizard = true
    }

    fun probeQbitForOnboarding() {
        if (isProbingOnboarding) return
        viewModelScope.launch {
            isProbingOnboarding = true
            // 1. Check SoftAP IP first (instant if phone joined MochiBot-Setup)
            val apRes = client.fetchStatus("192.168.4.1")
            if (apRes.isSuccess) {
                val st = apRes.getOrThrow()
                prefs.host = "192.168.4.1"
                host = "192.168.4.1"
                savedHosts = prefs.getSavedHosts()
                client.invalidateUdpHostCache()
                consecutivePollFailures = 0
                lanOnline = true
                status = st
                syncDeviceIdFromLan(st)
                updateTransportSelection()
                captureProvisionInfoIfAp("192.168.4.1")
                refreshWifiList()
                isProbingOnboarding = false
                showToast("Connected to ${st.botName} Setup AP!")
                return@launch
            }
            // 2. Otherwise check configured host / mochi.local
            val lanRes = client.fetchStatus(host)
            if (lanRes.isSuccess) {
                val st = lanRes.getOrThrow()
                consecutivePollFailures = 0
                lanOnline = true
                status = st
                syncDeviceIdFromLan(st)
                updateTransportSelection()
                refreshWifiList()
                isProbingOnboarding = false
                showToast("Connected to ${st.botName}!")
                return@launch
            }
            // 3. Fallback: auto-discover via mDNS
            isProbingOnboarding = false
            startLanDiscovery(autoConnectIfOffline = true)
        }
    }

    private suspend fun captureProvisionInfoIfAp(targetHost: String) {
        client.fetchProvisionInfo(targetHost).onSuccess { info ->
            if (info.deviceId.isNotBlank()) {
                pendingClaimDeviceId = info.deviceId
                prefs.pendingClaimDeviceId = info.deviceId
            }
            if (info.claimCode.isNotBlank()) {
                pendingClaimCode = info.claimCode
                prefs.pendingClaimCode = info.claimCode
            }
            if (info.cloudHost.isNotBlank()) {
                pendingClaimBroker = info.cloudHost
                prefs.pendingClaimBroker = info.cloudHost
            }
        }
    }

    fun clearClaimError() {
        claimErrorMessage = null
    }

    fun claimCloudAccount(username: String, password: String, onSuccess: () -> Unit = {}) {
        val cleanUser = username.trim()
        val devId = pendingClaimDeviceId.ifBlank { status.deviceId }.trim()
        val code = pendingClaimCode.trim()
        claimErrorMessage = null
        claimSuccessUser = null

        if (devId.isBlank() || code.isBlank()) {
            claimErrorMessage = "Missing Device ID or claim code. Connect to MochiBot-Setup AP first."
            return
        }
        if (!Regex("^[a-zA-Z0-9_-]{3,32}$").matches(cleanUser)) {
            claimErrorMessage = "Username must be 3-32 letters, numbers, _ or -."
            return
        }
        if (password.length < 6 || password.contains(':')) {
            claimErrorMessage = "Password must be 6+ characters and cannot contain ':'."
            return
        }

        viewModelScope.launch {
            isClaimingCloud = true
            val res = client.claimCloudAccount(
                claimUrl = prefs.claimApiUrl,
                deviceId = devId,
                claimCode = code,
                username = cleanUser,
                password = password
            )
            isClaimingCloud = false
            res.onSuccess { claimed ->
                val newCfg = CloudConfig(
                    enabled = true,
                    host = claimed.broker,
                    port = claimed.port,
                    username = claimed.username,
                    password = password,
                    deviceId = claimed.deviceId,
                    forceCloud = false
                )
                cloudConfig = newCfg
                prefs.cloudConfig = newCfg
                pendingClaimCode = ""
                prefs.pendingClaimCode = ""
                claimSuccessUser = claimed.username
                ensureCloudRunning()
                updateTransportSelection()
                // Belt-and-suspenders: if QBit is reachable on LAN right now, also push cloud config directly
                if (lanOnline && !status.mode.equals("AP", ignoreCase = true)) {
                    client.saveCloudConfig(host, newCfg)
                }
                showToast("Cloud account '${claimed.username}' linked!")
                onSuccess()
            }.onFailure { err ->
                claimErrorMessage = err.message ?: "Could not reach provisioning server. Ensure phone has internet."
            }
        }
    }

    fun resetCloudAccount() {
        viewModelScope.launch {
            val lanOk = if (transportMode == TransportMode.LAN) {
                val r = client.resetCloudAccount(host)
                r.isSuccess
            } else {
                false
            }
            val cleared = cloudConfig.copy(
                enabled = false,
                username = "",
                password = "",
                forceCloud = false
            )
            cloudConfig = cleared
            prefs.cloudConfig = cleared
            pendingClaimCode = ""
            prefs.pendingClaimCode = ""
            claimSuccessUser = null
            claimErrorMessage = null
            cloudClient.disconnect("Cloud account reset")
            updateTransportSelection()
            if (lanOk) {
                showToast("Cloud account reset on QBit & phone (Wi-Fi untouched)")
            } else {
                showToast("Cleared phone cloud login — connect on LAN to reset QBit too")
            }
        }
    }

    fun hasNotificationAccess(): Boolean =
        MochiMediaListenerService.isPermissionGranted(getApplication())

    fun openNotificationAccess() {
        MochiMediaListenerService.openNotificationAccessSettings(getApplication())
    }

    private fun measureCloudLatency() {
        val now = System.currentTimeMillis()
        if (!cloudClient.isBrokerConnected) return
        if (now - lastCloudPingSentMs < 5000L) return
        lastCloudPingSentMs = now
        pendingCloudPingMs = now
        viewModelScope.launch {
            val ok = cloudClient.publishCommand("ping")
            if (!ok) pendingCloudPingMs = 0L
        }
    }

    private fun updateTransportSelection() {
        val next = when {
            cloudConfig.enabled && cloudConfig.forceCloud ->
                if (cloudBrokerConnected && cloudBotOnline) TransportMode.CLOUD else TransportMode.OFFLINE
            lanOnline -> TransportMode.LAN
            cloudConfig.enabled && cloudBrokerConnected && cloudBotOnline -> TransportMode.CLOUD
            else -> TransportMode.OFFLINE
        }
        transportMode = next
        connected = (next != TransportMode.OFFLINE)
    }

    private fun ensureCloudRunning() {
        val cfg = cloudConfig
        if (!isAppForeground || !cfg.enabled || cfg.host.isBlank() || cfg.deviceId.isBlank()) {
            val why = when {
                !cfg.enabled -> "Disabled"
                !isAppForeground -> "Paused in background"
                else -> "Set Broker Host & Device ID"
            }
            cloudClient.disconnect(why)
            return
        }
        if (cfg.forceCloud || !lanOnline) {
            cloudClient.connect(cfg, viewModelScope)
        } else if (cloudClient.isBrokerConnected) {
            cloudClient.disconnect("Idle (On Local Wi-Fi)")
        }
    }

    private fun syncDeviceIdFromLan(st: MochiStatus) {
        if (st.deviceId.isNotBlank() && cloudConfig.deviceId.isBlank()) {
            val updated = cloudConfig.copy(deviceId = st.deviceId)
            cloudConfig = updated
            prefs.cloudConfig = updated
        }
    }

    private fun syncCloudFromLanIfEmpty() {
        if (cloudPulledFromLan) return
        cloudPulledFromLan = true
        viewModelScope.launch {
            client.fetchCloudConfig(host).onSuccess { remote ->
                val cur = cloudConfig
                if (cur.host.isBlank() && remote.host.isNotBlank()) {
                    val merged = cur.copy(
                        enabled = remote.enabled || cur.enabled,
                        host = remote.host,
                        port = remote.port,
                        username = remote.username.ifBlank { cur.username },
                        deviceId = remote.deviceId.ifBlank { cur.deviceId }
                    )
                    cloudConfig = merged
                    prefs.cloudConfig = merged
                    ensureCloudRunning()
                } else if (cur.deviceId.isBlank() && remote.deviceId.isNotBlank()) {
                    val merged = cur.copy(deviceId = remote.deviceId)
                    cloudConfig = merged
                    prefs.cloudConfig = merged
                }
            }
        }
    }

    fun setAppForeground(foreground: Boolean) {
        val wasForeground = isAppForeground
        isAppForeground = foreground
        if (!foreground) {
            stopStreaming()
            if (phoneTiltEnabled) phoneTiltController.stop()
            cloudClient.disconnect("Paused in background")
        } else if (!wasForeground) {
            if (phoneTiltEnabled) phoneTiltController.start()
            ensureCloudRunning()
            if (!(cloudConfig.enabled && cloudConfig.forceCloud)) {
                viewModelScope.launch {
                    val res = client.fetchStatus(host)
                    if (!isAppForeground) return@launch
                    if (res.isSuccess) {
                        consecutivePollFailures = 0
                        lanOnline = true
                        val st = res.getOrThrow()
                        status = st
                        syncDeviceIdFromLan(st)
                        updateTransportSelection()
                    }
                }
            }
        }
    }

    private fun startStatusPolling() {
        viewModelScope.launch {
            while (isActive) {
                if (!isAppForeground) {
                    delay(1000L)
                    continue
                }
                if (cloudConfig.enabled && cloudConfig.forceCloud) {
                    lanOnline = false
                    ensureCloudRunning()
                    updateTransportSelection()
                    if (transportMode == TransportMode.CLOUD &&
                        System.currentTimeMillis() - lastCloudPingSentMs >= 25000L) {
                        measureCloudLatency()
                    }
                    delay(2000L)
                    continue
                }
                val res = client.fetchStatus(host)
                if (!isAppForeground) continue
                if (res.isSuccess) {
                    val wasLan = lanOnline
                    consecutivePollFailures = 0
                    lanOnline = true
                    recordHttpPoll(true)
                    if (client.lastLanRttMs > 0) latencyMs = client.lastLanRttMs
                    val st = res.getOrThrow()
                    status = st
                    syncDeviceIdFromLan(st)
                    updateTransportSelection()
                    if (!wasLan) {
                        refreshWifiList()
                        syncCloudFromLanIfEmpty()
                    } else if (st.mode.equals("AP", ignoreCase = true) && activeWifiSsid.isNotEmpty()) {
                        activeWifiSsid = ""
                        refreshWifiList()
                    }
                    ensureCloudRunning()
                } else {
                    if (transportMode != TransportMode.CLOUD) {
                        recordHttpPoll(false)
                    } else if (System.currentTimeMillis() - lastCloudPingSentMs >= 25000L) {
                        measureCloudLatency()
                    }
                    consecutivePollFailures++
                    if (consecutivePollFailures >= 2) {
                        lanOnline = false
                        ensureCloudRunning()
                        updateTransportSelection()
                    }
                }
                val waitMs = when {
                    transportMode == TransportMode.CLOUD -> 12000L
                    isStreaming -> 4500L
                    else -> 3000L
                }
                delay(waitMs)
            }
        }
    }

    private fun recordHttpPoll(ok: Boolean) {
        if (httpPollHistory.size >= 50) httpPollHistory.removeFirst()
        httpPollHistory.addLast(ok)
        httpSampleCount = httpPollHistory.size
        httpFailedCount = httpPollHistory.count { !it }
        httpLossPct = (httpFailedCount * 100f) / httpSampleCount.coerceAtLeast(1)
    }

    private fun startPreviewTicker() {
        previewTickJob?.cancel()
        previewTickJob = viewModelScope.launch {
            while (isActive) {
                val count = activeClipFrameCount
                if (!isStreaming && count > 0) {
                    val nextIdx = (streamPreviewIndex + 1) % count
                    streamPreviewIndex = nextIdx
                    val frameBytes = if (nextIdx < sourceVideoFrames.size) {
                        val bmp = sourceVideoFrames[nextIdx]
                        val snap = streamConvertParams
                        withContext(Dispatchers.Default) {
                            if (!bmp.isRecycled) OledImageConverter.convert(bmp, snap)
                            else activeStreamPreviewFrame
                        }
                    } else if (nextIdx < vaultClipFrames.size) {
                        vaultClipFrames[nextIdx]
                    } else null

                    if (frameBytes != null) {
                        activeStreamPreviewFrame = frameBytes
                        streamPreviewRev++
                    }
                    delay((1000L / clipFps.coerceIn(4, 22)).coerceAtLeast(45L))
                } else {
                    delay(200L)
                }
            }
        }
    }

    fun showToast(msg: String) {
        toastMessage = msg
    }

    fun clearToast() {
        toastMessage = null
    }

    fun setTargetHost(newHost: String) {
        val clean = newHost.trim().removePrefix("http://").removePrefix("https://").trimEnd('/')
        if (clean.isEmpty()) return
        prefs.host = clean
        host = clean
        savedHosts = prefs.getSavedHosts()
        client.invalidateUdpHostCache()
        consecutivePollFailures = 0
        lanOnline = false
        httpPollHistory.clear()
        httpSampleCount = 0
        httpFailedCount = 0
        httpLossPct = 0f
        refreshStatusNow()
    }

    fun refreshStatusNow() {
        viewModelScope.launch {
            val res = client.fetchStatus(host)
            if (res.isSuccess) {
                consecutivePollFailures = 0
                lanOnline = true
                val st = res.getOrThrow()
                status = st
                syncDeviceIdFromLan(st)
                updateTransportSelection()
                refreshWifiList()
                ensureCloudRunning()
            } else {
                consecutivePollFailures = 2
                lanOnline = false
                ensureCloudRunning()
                updateTransportSelection()
                if (transportMode != TransportMode.CLOUD) {
                    showToast("Offline: could not reach $host")
                }
            }
        }
    }

    fun setOledDisplayTint(tint: OledTint) {
        oledTint = tint
        prefs.oledTint = tint
    }

    fun startLanDiscovery(autoConnectIfOffline: Boolean = true) {
        discoveredDevices = emptyList()
        isDiscovering = true
        discovery.startDiscovery(
            onFound = { dev ->
                viewModelScope.launch {
                    val cur = discoveredDevices.toMutableList()
                    if (cur.none { it.host == dev.host && it.serviceName == dev.serviceName }) {
                        val isQbit = dev.serviceName.contains("mochi", ignoreCase = true) ||
                            dev.serviceName.contains("qbit", ignoreCase = true)
                        if (isQbit) {
                            cur.add(0, dev)
                        } else {
                            cur.add(dev)
                        }
                        discoveredDevices = cur
                        if (autoConnectIfOffline && isQbit && !lanOnline) {
                            stopLanDiscovery()
                            setTargetHost(dev.host)
                            showToast("Auto-connected to ${dev.serviceName} (${dev.host})")
                        }
                    }
                }
            },
            onError = { msg ->
                viewModelScope.launch {
                    isDiscovering = false
                    showToast(msg)
                }
            }
        )
        viewModelScope.launch {
            delay(8000)
            stopLanDiscovery()
        }
    }

    fun stopLanDiscovery() {
        discovery.stopDiscovery()
        isDiscovering = false
    }

    // ---- Controller & Arcade Calls ----

    fun setEmotion(id: Int) = firePost("/api/emotion", mapOf("id" to id.toString()))

    fun doAction(type: String) = firePost("/api/action", mapOf("type" to type))

    private fun onPhoneTiltSample(x: Float, y: Float) {
        phoneTiltX = x
        phoneTiltY = y
        sendGaze(x, y, force = true)
    }

    fun togglePhoneTilt(enabled: Boolean) {
        if (enabled && !phoneTiltAvailable) {
            showToast("Phone accelerometer/gravity sensor unavailable")
            return
        }
        phoneTiltEnabled = enabled
        if (enabled) {
            phoneTiltController.setSensitivity(phoneTiltSensitivity)
            phoneTiltController.start()
            showToast("Phone Tilt ON — current angle is neutral")
        } else {
            phoneTiltController.stop()
            phoneTiltX = 0f
            phoneTiltY = 0f
            centerGaze()
        }
    }

    fun recenterPhoneTilt() {
        phoneTiltController.recenter()
        phoneTiltX = 0f
        phoneTiltY = 0f
        centerGaze()
        showToast("Phone tilt zeroed")
    }

    fun updatePhoneTiltSensitivity(value: Float) {
        phoneTiltSensitivity = value.coerceIn(0.5f, 2.0f)
        phoneTiltController.setSensitivity(phoneTiltSensitivity)
    }

    fun toggleGamepad(enabled: Boolean) {
        gamepadEnabled = enabled
        refreshConnectedGamepad()
        if (!enabled) centerGaze()
    }

    fun refreshConnectedGamepad() {
        var foundName: String? = null
        for (id in InputDevice.getDeviceIds()) {
            val dev = InputDevice.getDevice(id) ?: continue
            val src = dev.sources
            val isPad = (src and InputDevice.SOURCE_GAMEPAD) == InputDevice.SOURCE_GAMEPAD ||
                (src and InputDevice.SOURCE_JOYSTICK) == InputDevice.SOURCE_JOYSTICK
            if (isPad && !dev.isVirtual) {
                foundName = dev.name
                break
            }
        }
        connectedGamepadName = foundName
    }

    fun onGamepadStick(x: Float, y: Float, force: Boolean = false) {
        if (!gamepadEnabled) return
        sendGaze(x, y, force = force)
    }

    fun sendGaze(x: Float, y: Float, force: Boolean = false) {
        liveGazeX = x.coerceIn(-1f, 1f)
        liveGazeY = y.coerceIn(-1f, 1f)
        val now = System.currentTimeMillis()
        if (transportMode == TransportMode.CLOUD) {
            if (!force && now - lastGazeSentMs < 160L) return
            lastGazeSentMs = now
            lastControlX = x
            lastControlY = y
            val sx = "%.2f".format(Locale.US, x)
            val sy = "%.2f".format(Locale.US, y)
            viewModelScope.launch {
                cloudClient.publishCommand("gaze?x=$sx&y=$sy")
            }
            return
        }
        if (!force && now - lastGazeSentMs < 33L) return
        lastGazeSentMs = now
        lastControlX = x
        lastControlY = y
        val udpPort = status.udpPort.takeIf { it > 0 } ?: 4210
        val useUdpCtrl = GitHubUpdater.isAtLeastSemver(status.fw, "2.8.1")
        viewModelScope.launch {
            if (useUdpCtrl) {
                client.sendUdpControl(host, udpPort, x, y)
            } else {
                client.postForm(
                    host,
                    "/api/gaze",
                    mapOf("x" to "%.2f".format(Locale.US, x), "y" to "%.2f".format(Locale.US, y))
                )
            }
        }
    }

    fun centerGaze() {
        lastControlX = 0f
        lastControlY = 0f
        liveGazeX = 0f
        liveGazeY = 0f
        if (transportMode == TransportMode.CLOUD) {
            viewModelScope.launch {
                cloudClient.publishCommand("gaze?center=1")
            }
            return
        }
        val udpPort = status.udpPort.takeIf { it > 0 } ?: 4210
        if (GitHubUpdater.isAtLeastSemver(status.fw, "2.8.1")) {
            viewModelScope.launch {
                client.sendUdpControl(host, udpPort, 0f, 0f, center = true)
            }
        } else {
            firePost("/api/gaze", mapOf("center" to "1"))
        }
    }

    fun joyTap() {
        if (transportMode == TransportMode.CLOUD) {
            if (status.modeId in 2..7) gameCmd("tap") else doAction("tap")
            return
        }
        val udpPort = status.udpPort.takeIf { it > 0 } ?: 4210
        if (GitHubUpdater.isAtLeastSemver(status.fw, "2.8.1")) {
            viewModelScope.launch {
                client.sendUdpControl(host, udpPort, lastControlX, lastControlY, tap = true)
            }
        } else if (status.modeId in 2..7) {
            gameCmd("tap")
        } else {
            doAction("tap")
        }
    }

    fun sendBanner(msg: String, durationMs: Int, dockRight: Boolean) {
        val clean = msg.trim()
        if (clean.isEmpty()) return
        firePost(
            "/api/banner",
            mapOf(
                "msg" to clean,
                "ms" to durationMs.toString(),
                "right" to if (dockRight) "1" else "0"
            ),
            okToast = "Speech bubble sent!"
        )
    }

    fun playMacro(id: Int) = firePost("/api/macro", mapOf("id" to id.toString()), "Macro started!")

    fun startPomodoro(minutes: Int) = firePost("/api/pomodoro", mapOf("min" to minutes.toString()))

    fun gameCmd(mode: String) = firePost("/api/game", mapOf("mode" to mode))

    fun toggleClock(open: Boolean) {
        firePost("/api/clock", mapOf("open" to if (open) "1" else "0"))
    }

    fun saveIdentity(botName: String, userName: String) {
        firePost(
            "/api/identity",
            mapOf("botName" to botName.trim(), "userName" to userName.trim()),
            "Names saved!"
        )
    }

    fun calibrateImu() = firePost("/api/calibrate", emptyMap(), "IMU calibrated!")

    fun calibrateBatteryFull() =
        firePost("/api/action", mapOf("type" to "battcal", "mv" to "4200"), "Battery calibrated to 4.20V (100%)!")

    fun calibrateBatteryExactMv(mv: Int) =
        firePost("/api/action", mapOf("type" to "battcal", "mv" to mv.toString()), "Battery calibrated to ${"%.2f".format(mv / 1000f)}V!")

    fun resetBatteryCalibration() =
        firePost("/api/action", mapOf("type" to "battcal", "mv" to "0"), "Battery calibration reset (1.000x)")

    fun updateSettings(params: Map<String, String>) {
        firePost("/api/settings", params, "Settings saved")
    }

    fun refreshWifiList() {
        viewModelScope.launch {
            client.fetchWifiList(host).onSuccess { (list, active) ->
                savedWifiSsids = list
                activeWifiSsid = active
            }
        }
    }

    fun scanNearbyWifi() {
        if (transportMode != TransportMode.LAN) {
            showToast("Connect to QBit on local Wi-Fi or AP to scan")
            return
        }
        if (isScanningWifi) return
        viewModelScope.launch {
            isScanningWifi = true
            val res = client.scanWifiNetworks(host)
            isScanningWifi = false
            res.onSuccess { list ->
                scannedWifiNetworks = list
                if (list.isEmpty()) {
                    showToast("No 2.4 GHz Wi-Fi networks found")
                } else {
                    showToast("Found ${list.size} network(s) — tap one to connect")
                }
            }.onFailure { err ->
                showToast(err.message ?: "Wi-Fi scan failed")
            }
        }
    }

    fun addWifiNetwork(ssid: String, pass: String, reboot: Boolean) {
        if (transportMode != TransportMode.LAN) {
            showToast("Wi-Fi setup requires local Wi-Fi (LAN)")
            return
        }
        val clean = ssid.trim()
        if (clean.isEmpty()) {
            showToast("Enter Wi-Fi SSID")
            return
        }
        viewModelScope.launch {
            val res = client.addWifi(host, clean, pass, reboot)
            if (res.isSuccess) {
                val bodyStr = res.getOrNull().orEmpty().trim()
                if (bodyStr.startsWith("{")) {
                    runCatching {
                        val j = JSONObject(bodyStr)
                        val did = j.optString("device_id", "")
                        val cc = j.optString("claim_code", "")
                        val ch = j.optString("cloud_host", "")
                        if (did.isNotBlank()) {
                            pendingClaimDeviceId = did
                            prefs.pendingClaimDeviceId = did
                        }
                        if (cc.isNotBlank()) {
                            pendingClaimCode = cc
                            prefs.pendingClaimCode = cc
                        }
                        if (ch.isNotBlank()) {
                            pendingClaimBroker = ch
                            prefs.pendingClaimBroker = ch
                        }
                    }
                }
                if (reboot) {
                    savedWifiSsids = emptyList()
                    activeWifiSsid = ""
                    scannedWifiNetworks = emptyList()
                    lanOnline = false
                    consecutivePollFailures = 2
                    client.invalidateUdpHostCache()
                    if (host == "192.168.4.1") {
                        prefs.host = "mochi.local"
                        host = "mochi.local"
                    }
                    updateTransportSelection()
                    showToast("Saved $clean — rebooting QBit & scanning LAN...")
                    viewModelScope.launch {
                        delay(4500L)
                        if (!lanOnline && isAppForeground) {
                            startLanDiscovery(autoConnectIfOffline = true)
                        }
                        delay(9000L)
                        if (!lanOnline && isAppForeground) {
                            startLanDiscovery(autoConnectIfOffline = true)
                        }
                    }
                } else {
                    showToast("Saved $clean (up to 5 slots)")
                    refreshWifiList()
                }
            } else {
                showToast(res.exceptionOrNull()?.message ?: "Failed to save Wi-Fi")
            }
        }
    }

    fun deleteWifiNetwork(index: Int) {
        if (transportMode == TransportMode.CLOUD) {
            showToast("Wi-Fi setup requires local Wi-Fi (LAN)")
            return
        }
        viewModelScope.launch {
            val res = client.deleteWifi(host, index)
            if (res.isSuccess) {
                showToast("Removed Wi-Fi network")
                refreshWifiList()
            } else {
                showToast(res.exceptionOrNull()?.message ?: "Failed to remove Wi-Fi")
            }
        }
    }

    fun saveWifi(ssid: String, pass: String) = addWifiNetwork(ssid, pass, reboot = true)

    fun resetWifi() {
        if (transportMode != TransportMode.LAN) {
            showToast("Wi-Fi reset requires local Wi-Fi (LAN)")
            return
        }
        viewModelScope.launch {
            val res = client.postForm(host, "/api/wifi/reset", emptyMap())
            if (res.isSuccess) {
                savedWifiSsids = emptyList()
                activeWifiSsid = ""
                scannedWifiNetworks = emptyList()
                lanOnline = false
                consecutivePollFailures = 2
                client.invalidateUdpHostCache()
                updateTransportSelection()
                showToast("Reset to MochiBot-Setup AP (connect phone to 192.168.4.1)")
            } else {
                showToast(res.exceptionOrNull()?.message ?: "Failed to reset Wi-Fi")
            }
        }
    }

    fun saveCloudConfigOnPhone(rawCfg: CloudConfig) {
        val cleaned = rawCfg.copy(
            host = rawCfg.host.trim(),
            port = rawCfg.port.coerceIn(1, 65535),
            username = rawCfg.username.trim(),
            deviceId = rawCfg.deviceId.trim().ifBlank { status.deviceId }
        )
        cloudConfig = cleaned
        prefs.cloudConfig = cleaned
        if (!cleaned.forceCloud) {
            consecutivePollFailures = 0
        } else {
            lanOnline = false
        }
        ensureCloudRunning()
        updateTransportSelection()
        showToast("Cloud settings saved on phone")
    }

    fun syncCloudConfigToMochi(rawCfg: CloudConfig) {
        val cleaned = rawCfg.copy(
            host = rawCfg.host.trim(),
            port = rawCfg.port.coerceIn(1, 65535),
            username = rawCfg.username.trim(),
            deviceId = rawCfg.deviceId.trim().ifBlank { status.deviceId }
        )
        cloudConfig = cleaned
        prefs.cloudConfig = cleaned
        if (transportMode != TransportMode.LAN) {
            showToast("Saved on phone — connect on local Wi-Fi to sync to Mochi")
            ensureCloudRunning()
            updateTransportSelection()
            return
        }
        viewModelScope.launch {
            val res = client.saveCloudConfig(host, cleaned)
            if (res.isSuccess) {
                showToast(if (cleaned.enabled) "Saved & synced to QBit!" else "Cloud disabled on QBit (heap freed)")
                delay(400L)
                client.fetchStatus(host).onSuccess { st ->
                    if (client.lastLanRttMs > 0) latencyMs = client.lastLanRttMs
                    status = st
                    syncDeviceIdFromLan(st)
                }
                ensureCloudRunning()
                updateTransportSelection()
            } else {
                showToast(res.exceptionOrNull()?.message ?: "Failed to sync Cloud settings")
            }
        }
    }

    private fun encodeCloudCmd(path: String, params: Map<String, String>): String {
        val cmd = path.removePrefix("/api/").trim('/')
        if (params.isEmpty()) return cmd
        val query = params.entries.joinToString("&") { (k, v) ->
            "$k=${URLEncoder.encode(v, "UTF-8")}"
        }
        return "$cmd?$query"
    }

    private fun firePost(path: String, params: Map<String, String>, okToast: String? = null) {
        viewModelScope.launch {
            if (transportMode == TransportMode.CLOUD) {
                val ok = cloudClient.publishCommand(encodeCloudCmd(path, params))
                if (ok) {
                    if (okToast != null) showToast(okToast)
                } else {
                    showToast("Cloud command failed")
                }
                return@launch
            }
            val res = client.postForm(host, path, params)
            if (res.isSuccess) {
                if (okToast != null) showToast(okToast)
                if (!isStreaming) {
                    client.fetchStatus(host).onSuccess { st ->
                        consecutivePollFailures = 0
                        lanOnline = true
                        status = st
                        syncDeviceIdFromLan(st)
                        updateTransportSelection()
                    }
                }
            } else {
                showToast(res.exceptionOrNull()?.message ?: "Request failed")
            }
        }
    }

    // ---- Image Studio Engine ----

    fun loadImageFromUri(uri: Uri) {
        viewModelScope.launch {
            val bmp = withContext(Dispatchers.IO) {
                runCatching {
                    val app = getApplication<Application>()
                    @Suppress("DEPRECATION")
                    val raw = if (Build.VERSION.SDK_INT >= 28) {
                        val src = ImageDecoder.createSource(app.contentResolver, uri)
                        ImageDecoder.decodeBitmap(src) { decoder, _, _ ->
                            decoder.isMutableRequired = true
                            decoder.allocator = ImageDecoder.ALLOCATOR_SOFTWARE
                        }
                    } else {
                        MediaStore.Images.Media.getBitmap(app.contentResolver, uri)
                    }
                    // Downscale huge camera images cleanly to max 1024px edge before live tuning
                    val maxDim = 1024
                    if (raw.width > maxDim || raw.height > maxDim) {
                        val scale = maxDim.toFloat() / maxOf(raw.width, raw.height).toFloat()
                        Bitmap.createScaledBitmap(
                            raw,
                            (raw.width * scale).toInt().coerceAtLeast(1),
                            (raw.height * scale).toInt().coerceAtLeast(1),
                            true
                        ).also { raw.recycle() }
                    } else {
                        raw
                    }
                }.getOrNull()
            }
            if (bmp == null) {
                showToast("Could not decode image")
                return@launch
            }
            sourceBitmap?.recycle()
            sourceBitmap = bmp
            hasSourceImage = true
            clearUndo()
            convertParams = ConvertParams.fromPreset(ImagePreset.PORTRAIT)
            reprocessImage()
        }
    }

    fun updateConvertParams(transform: (ConvertParams) -> ConvertParams) {
        convertParams = transform(convertParams)
        if (sourceBitmap != null) {
            clearUndo()
            reprocessImage()
        }
    }

    fun applyImagePreset(preset: ImagePreset) {
        convertParams = ConvertParams.fromPreset(preset, convertParams)
        if (sourceBitmap != null) {
            clearUndo()
            reprocessImage()
        }
    }

    private fun reprocessImage() {
        val src = sourceBitmap ?: return
        reprocessJob?.cancel()
        reprocessJob = viewModelScope.launch {
            delay(20)
            val paramsSnap = convertParams
            val frame = withContext(Dispatchers.Default) {
                OledImageConverter.convert(src, paramsSnap)
            }
            currentFrame = frame
            frameRev++
        }
    }

    fun pushUndoCheckpoint() {
        if (undoStack.size >= 15) undoStack.removeFirst()
        undoStack.addLast(currentFrame.copyOf())
        canUndo = true
        redoStack.clear()
        canRedo = false
    }

    fun paintPixel(px: Int, py: Int, drawWhite: Boolean, radius: Int) {
        currentFrame = OledImageConverter.applyBrush(currentFrame, px, py, drawWhite, radius)
        frameRev++
    }

    fun undoPixelEdit() {
        if (undoStack.isEmpty()) return
        if (redoStack.size >= 15) redoStack.removeFirst()
        redoStack.addLast(currentFrame.copyOf())
        currentFrame = undoStack.removeLast()
        canUndo = undoStack.isNotEmpty()
        canRedo = true
        frameRev++
    }

    fun redoPixelEdit() {
        if (redoStack.isEmpty()) return
        if (undoStack.size >= 15) undoStack.removeFirst()
        undoStack.addLast(currentFrame.copyOf())
        currentFrame = redoStack.removeLast()
        canUndo = true
        canRedo = redoStack.isNotEmpty()
        frameRev++
    }

    fun invertCurrentFrame() {
        pushUndoCheckpoint()
        currentFrame = OledImageConverter.invertFrame(currentFrame)
        frameRev++
    }

    fun clearStudioCanvas() {
        pushUndoCheckpoint()
        sourceBitmap?.recycle()
        sourceBitmap = null
        hasSourceImage = false
        currentFrame = OledImageConverter.blankFrame()
        frameRev++
    }

    private fun clearUndo() {
        undoStack.clear()
        redoStack.clear()
        canUndo = false
        canRedo = false
    }

    fun sendStudioFrameToMochi() {
        stopStreaming()
        viewModelScope.launch {
            if (transportMode == TransportMode.CLOUD) {
                val ok = cloudClient.publishCommand("bitmap?hex=${MochiClient.frameToHex(currentFrame)}")
                if (ok) showToast("Shown on OLED (Cloud)!")
                else showToast("Cloud send failed")
                return@launch
            }
            val res = client.sendBitmapXbm(host, currentFrame)
            if (res.isSuccess) showToast("Shown on OLED!")
            else showToast(res.exceptionOrNull()?.message ?: "Failed to send")
        }
    }

    fun clearMochiOled() {
        stopStreaming()
        firePost("/api/bitmap", mapOf("clear" to "1"), "Returned to Face")
    }

    fun saveStudioStickerToVault(name: String) {
        viewModelScope.launch(Dispatchers.IO) {
            vault.saveSticker(name, currentFrame)
            val all = vault.loadAll()
            withContext(Dispatchers.Main) {
                vaultItems = all
                showToast("Saved sticker to Vault!")
            }
        }
    }

    // ---- Video / GIF Streamer & Vault ----

    fun hasLoadedMediaSource(): Boolean = lastMediaUri != null

    fun hasTransformableSource(): Boolean = sourceVideoFrames.isNotEmpty()

    private suspend fun replaceVideoFrames(newSource: List<Bitmap>, newVault: List<ByteArray>) {
        streamJob?.cancelAndJoin()
        streamJob = null
        isStreaming = false
        previewTickJob?.cancelAndJoin()
        previewTickJob = null
        streamPreviewJob?.cancelAndJoin()
        streamPreviewJob = null

        val old = sourceVideoFrames
        sourceVideoFrames = newSource
        vaultClipFrames = newVault
        activeClipFrameCount = if (newSource.isNotEmpty()) newSource.size else newVault.size
        streamPreviewIndex = 0

        old.forEach { bmp ->
            if (!bmp.isRecycled) bmp.recycle()
        }

        if (newSource.isNotEmpty()) {
            val snap = streamConvertParams
            activeStreamPreviewFrame = withContext(Dispatchers.Default) {
                OledImageConverter.convert(newSource[0], snap)
            }
            streamPreviewRev++
        } else if (newVault.isNotEmpty()) {
            activeStreamPreviewFrame = newVault[0]
            streamPreviewRev++
        } else {
            activeStreamPreviewFrame = OledImageConverter.blankFrame()
            streamPreviewRev++
        }
        startPreviewTicker()
    }

    fun loadMediaUri(uri: Uri) {
        lastMediaUri = uri
        streamTrimFpsDirty = false
        extractClipFromLastUri()
    }

    fun updateStreamTransform(transform: (ConvertParams) -> ConvertParams) {
        val next = transform(streamConvertParams)
        streamConvertParams = next
        streamAlgo = next.algo
        val srcList = sourceVideoFrames
        if (srcList.isEmpty()) return
        val idx = streamPreviewIndex.coerceIn(0, srcList.lastIndex)
        val bmp = srcList[idx]
        if (bmp.isRecycled) return

        streamPreviewJob?.cancel()
        streamPreviewJob = viewModelScope.launch {
            delay(16)
            val snap = streamConvertParams
            val frame = withContext(Dispatchers.Default) {
                if (!bmp.isRecycled) OledImageConverter.convert(bmp, snap) else null
            }
            if (frame != null) {
                activeStreamPreviewFrame = frame
                streamPreviewRev++
            }
        }
    }

    fun updateStreamConfig(
        fps: Int = clipFps,
        algo: OledAlgo = streamAlgo,
        loop: Boolean = streamLoop,
        tStart: Float = trimStart,
        tEnd: Float = trimEnd,
        reextract: Boolean = false
    ) {
        val fpsChanged = (fps.coerceIn(4, 22) != clipFps)
        val trimChanged = (kotlin.math.abs(tStart - trimStart) > 0.01f || kotlin.math.abs(tEnd - trimEnd) > 0.01f)
        clipFps = fps.coerceIn(4, 22)
        streamAlgo = algo
        streamLoop = loop
        trimStart = tStart.coerceIn(0f, 0.9f)
        trimEnd = tEnd.coerceIn(trimStart + 0.05f, 1.0f)
        streamConvertParams = streamConvertParams.copy(
            algo = algo,
            despeckle = algo != OledAlgo.BAYER_4X4 && algo != OledAlgo.BAYER_8X8
        )
        if (reextract && lastMediaUri != null) {
            extractClipFromLastUri()
        } else {
            if ((fpsChanged || trimChanged) && lastMediaUri != null) {
                streamTrimFpsDirty = true
            }
            updateStreamTransform { it.copy(algo = algo, despeckle = algo != OledAlgo.BAYER_4X4 && algo != OledAlgo.BAYER_8X8) }
        }
    }

    private fun extractClipFromLastUri() {
        val uri = lastMediaUri ?: return
        if (isExtracting) return
        stopStreaming()
        isExtracting = true
        extractProgress = 0f
        viewModelScope.launch {
            val res = MediaFrameExtractor.extractSourceFrames(
                context = getApplication(),
                uri = uri,
                fps = clipFps,
                trimStartFrac = trimStart,
                trimEndFrac = trimEnd,
                onProgress = { p -> extractProgress = p }
            )
            isExtracting = false
            res.onSuccess { clip ->
                replaceVideoFrames(newSource = clip.frames, newVault = emptyList())
                streamTrimFpsDirty = false
                showToast("Ready: ${clip.frames.size} frames @ ${clip.fps} FPS (live pan/zoom)")
            }.onFailure { err ->
                showToast("Decode error: ${err.message}")
            }
        }
    }

    fun startStreamingClip() {
        val total = activeClipFrameCount
        if (total == 0) {
            showToast("Pick a Video/GIF or Clip first")
            return
        }
        if (transportMode != TransportMode.LAN) {
            showToast(
                if (transportMode == TransportMode.CLOUD) "Video streaming requires local Wi-Fi (LAN)"
                else "Connect to Mochi over Wi-Fi to stream"
            )
            return
        }
        streamJob?.cancel()
        isStreaming = true
        val srcSnap = sourceVideoFrames
        val vaultSnap = vaultClipFrames
        val fpsSnapshot = clipFps.coerceIn(4, 22)
        val udpPort = status.udpPort.takeIf { it > 0 } ?: 4210
        val loop = streamLoop
        val useBuffered = GitHubUpdater.isAtLeastSemver(status.fw, "2.7.1")

        streamJob = viewModelScope.launch {
            var idx = 0
            var seq = 0
            val periodMs = (1000L / fpsSnapshot).coerceAtLeast(40L)
            val burstLimit = if (useBuffered && total > 1) minOf(8, total) else 0
            while (isActive && isStreaming) {
                val t0 = System.currentTimeMillis()
                val frameBytes = if (idx < srcSnap.size) {
                    val bmp = srcSnap[idx]
                    val snap = streamConvertParams
                    withContext(Dispatchers.Default) {
                        if (!bmp.isRecycled) OledImageConverter.convert(bmp, snap)
                        else activeStreamPreviewFrame
                    }
                } else {
                    vaultSnap.getOrElse(idx) { activeStreamPreviewFrame }
                }
                val pktSeq = seq
                seq++
                client.sendUdpFrame(
                    host = host,
                    port = udpPort,
                    frame1024 = frameBytes,
                    fps = fpsSnapshot,
                    seq = pktSeq,
                    useBufferedHeader = useBuffered
                )
                activeStreamPreviewFrame = frameBytes
                streamPreviewIndex = idx
                streamPreviewRev++
                idx++
                if (idx >= total) {
                    if (loop) idx = 0 else break
                }
                val spent = System.currentTimeMillis() - t0
                val sleepMs = if (pktSeq < burstLimit) {
                    (18L - spent).coerceAtLeast(2L)
                } else {
                    (periodMs - spent).coerceAtLeast(5L)
                }
                delay(sleepMs)
            }
            if (isStreaming) {
                stopStreaming()
            }
        }
    }

    fun stopStreaming() {
        val wasStreaming = isStreaming
        isStreaming = false
        streamJob?.cancel()
        streamJob = null
        if (wasStreaming) {
            val udpPort = status.udpPort.takeIf { it > 0 } ?: 4210
            viewModelScope.launch {
                client.sendUdpStop(host, udpPort)
            }
        }
    }

    fun saveActiveClipToVault(name: String) {
        if (activeClipFrameCount == 0) return
        val srcSnap = sourceVideoFrames
        val vaultSnap = vaultClipFrames
        val paramsSnap = streamConvertParams
        val fpsSnap = clipFps
        viewModelScope.launch {
            val encodedFrames: List<ByteArray> = withContext(Dispatchers.Default) {
                if (srcSnap.isNotEmpty()) {
                    srcSnap.filter { !it.isRecycled }.map { bmp ->
                        OledImageConverter.convert(bmp, paramsSnap)
                    }
                } else {
                    vaultSnap
                }
            }
            if (encodedFrames.isEmpty()) return@launch
            withContext(Dispatchers.IO) {
                vault.saveClip(name, fpsSnap, encodedFrames)
                val all = vault.loadAll()
                withContext(Dispatchers.Main) {
                    vaultItems = all
                    showToast("Clip saved to Vault!")
                }
            }
        }
    }

    fun openVaultItem(item: VaultItem) {
        viewModelScope.launch(Dispatchers.IO) {
            if (item.type == VaultItemType.STICKER) {
                val f = vault.loadStickerFrame(item.id) ?: return@launch
                val stickerBmp = OledImageConverter.frameToPreviewBitmap(
                    f,
                    onColor = android.graphics.Color.WHITE,
                    offColor = android.graphics.Color.BLACK
                )
                withContext(Dispatchers.Main) {
                    reprocessJob?.cancel()
                    sourceBitmap?.recycle()
                    sourceBitmap = stickerBmp
                    hasSourceImage = true
                    clearUndo()
                    convertParams = ConvertParams(
                        algo = OledAlgo.OTSU_HARD,
                        fitCover = false,
                        zoom = 1f,
                        panX = 0f,
                        panY = 0f,
                        rotationDeg = 0f,
                        brightness = 0f,
                        contrast = 1f,
                        gamma = 1f,
                        sharpen = 0f,
                        localContrast = 0f,
                        thresholdOffset = 0f,
                        despeckle = false,
                        thicken = false,
                        invert = false
                    )
                    currentFrame = f
                    frameRev++
                    if (connected) {
                        sendStudioFrameToMochi()
                    } else {
                        showToast("Loaded sticker offline (${item.name})")
                    }
                }
            } else {
                val pair = vault.loadClipFrames(item.id) ?: return@launch
                withContext(Dispatchers.Main) {
                    lastMediaUri = null
                    streamTrimFpsDirty = false
                    clipFps = pair.first
                    replaceVideoFrames(newSource = emptyList(), newVault = pair.second)
                    if (connected) {
                        startStreamingClip()
                    } else {
                        showToast("Loaded clip offline (${pair.second.size} frames)")
                    }
                }
            }
        }
    }

    fun deleteVaultItem(item: VaultItem) {
        viewModelScope.launch(Dispatchers.IO) {
            vault.delete(item)
            val all = vault.loadAll()
            withContext(Dispatchers.Main) {
                vaultItems = all
            }
        }
    }

    fun linkVaultFolder(treeUri: Uri) {
        val app = getApplication<Application>()
        runCatching {
            app.contentResolver.takePersistableUriPermission(
                treeUri,
                Intent.FLAG_GRANT_READ_URI_PERMISSION or Intent.FLAG_GRANT_WRITE_URI_PERMISSION
            )
        }
        val label = DocumentFile.fromTreeUri(app, treeUri)?.name ?: "QBitVault"
        viewModelScope.launch(Dispatchers.IO) {
            val ok = vault.migrateToTree(treeUri)
            val all = vault.loadAll()
            withContext(Dispatchers.Main) {
                if (ok) {
                    prefs.vaultTreeUri = treeUri.toString()
                    prefs.vaultFolderLabel = label
                    vaultFolderLabel = label
                    isCustomVaultLinked = true
                    vaultItems = all
                    showToast("Vault linked to $label (with PNG exports!)")
                } else {
                    showToast("Could not access selected folder")
                }
            }
        }
    }

    fun unlinkVaultFolder() {
        viewModelScope.launch(Dispatchers.IO) {
            vault.setTreeUri(null)
            prefs.vaultTreeUri = ""
            prefs.vaultFolderLabel = "Private App Storage"
            val all = vault.loadAll()
            withContext(Dispatchers.Main) {
                vaultFolderLabel = "Private App Storage"
                isCustomVaultLinked = false
                vaultItems = all
                showToast("Switched back to Private App Storage")
            }
        }
    }

    // ---- GitHub Auto-Updater & Dual OTA ----

    fun updateGithubConfig(repo: String, autoCheck: Boolean) {
        githubRepo = repo.trim()
        autoCheckUpdates = autoCheck
        prefs.githubRepo = githubRepo
        prefs.autoCheckUpdates = autoCheck
    }

    fun checkForUpdates(silent: Boolean = false) {
        if (githubRepo.isBlank()) {
            if (!silent) showToast("Set GitHub owner/repo first")
            return
        }
        isCheckingUpdate = true
        updateStatusText = "Checking GitHub Releases..."
        viewModelScope.launch {
            val res = updater.checkLatestRelease(githubRepo, status.fw)
            isCheckingUpdate = false
            res.onSuccess { info ->
                releaseInfo = info
                updateStatusText = when {
                    info.hasAppUpdate && info.hasFirmwareUpdate ->
                        "Update ${info.tagName}: App + ESP32 FW ready!"
                    info.hasAppUpdate ->
                        "App update ${info.tagName} available!"
                    info.hasFirmwareUpdate ->
                        "ESP32 Firmware ${info.tagName} available!"
                    else ->
                        "Up to date (${info.tagName})"
                }
                if (!silent && (info.hasAppUpdate || info.hasFirmwareUpdate)) {
                    showToast(updateStatusText)
                }
            }.onFailure { err ->
                updateStatusText = err.message ?: "Update check failed"
                if (!silent) showToast(updateStatusText)
            }
        }
    }

    fun installRemoteApkUpdate() {
        val info = releaseInfo ?: return
        val url = info.apkUrl ?: run {
            showToast("No .apk asset in ${info.tagName}")
            return
        }
        viewModelScope.launch {
            updateProgress = 0f
            updateStatusText = "Downloading ${info.apkName ?: "APK"}..."
            val res = updater.downloadAndInstallApk(
                context = getApplication(),
                apkUrl = url,
                apkName = info.apkName ?: "MochiCompanion.apk",
                onProgress = { p -> updateProgress = p }
            )
            updateProgress = -1f
            res.onSuccess {
                updateStatusText = "Opening Android installer..."
            }.onFailure { err ->
                updateStatusText = "APK install error: ${err.message}"
                showToast(updateStatusText)
            }
        }
    }

    fun flashRemoteFirmwareOta() {
        val info = releaseInfo ?: return
        val url = info.fwBinUrl ?: run {
            showToast("No .bin asset in ${info.tagName}")
            return
        }
        if (transportMode != TransportMode.LAN) {
            showToast("ESP32 OTA requires local Wi-Fi (LAN)")
            return
        }
        viewModelScope.launch {
            updateProgress = 0f
            updateStatusText = "Downloading ${info.fwBinName ?: "firmware.bin"}..."
            val bytesRes = updater.downloadBytes(url) { p -> updateProgress = p * 0.45f }
            val bytes = bytesRes.getOrElse { err ->
                updateProgress = -1f
                updateStatusText = err.message ?: "Download failed"
                showToast(updateStatusText)
                return@launch
            }
            updateStatusText = "Flashing Mochi wirelessly..."
            val otaRes = client.uploadOtaFirmware(
                host = host,
                bytes = bytes,
                fileName = info.fwBinName ?: "mochi-firmware.bin",
                onProgress = { p -> updateProgress = 0.45f + p * 0.55f }
            )
            updateProgress = -1f
            otaRes.onSuccess {
                updateStatusText = "OTA complete! Mochi is rebooting..."
                showToast("ESP32 updated & rebooting!")
            }.onFailure { err ->
                updateStatusText = "OTA error: ${err.message}"
                showToast(updateStatusText)
            }
        }
    }

    fun flashLocalFirmwareOta(uri: Uri) {
        if (transportMode != TransportMode.LAN) {
            showToast("ESP32 OTA requires local Wi-Fi (LAN)")
            return
        }
        viewModelScope.launch {
            updateProgress = 0f
            updateStatusText = "Reading firmware binary..."
            val bytes = withContext(Dispatchers.IO) {
                getApplication<Application>().contentResolver.openInputStream(uri)?.use { it.readBytes() }
            }
            if (bytes == null || bytes.isEmpty()) {
                updateProgress = -1f
                showToast("Failed to read .bin file")
                return@launch
            }
            updateStatusText = "Flashing Mochi wirelessly..."
            val otaRes = client.uploadOtaFirmware(
                host = host,
                bytes = bytes,
                fileName = "firmware.bin",
                onProgress = { p -> updateProgress = p }
            )
            updateProgress = -1f
            otaRes.onSuccess {
                updateStatusText = "OTA complete! Mochi is rebooting..."
                showToast("ESP32 updated & rebooting!")
            }.onFailure { err ->
                updateStatusText = "OTA error: ${err.message}"
                showToast(updateStatusText)
            }
        }
    }

    override fun onCleared() {
        super.onCleared()
        phoneTiltController.stop()
        cloudClient.disconnect()
        stopStreaming()
        previewTickJob?.cancel()
        streamPreviewJob?.cancel()
        discovery.stopDiscovery()
        sourceBitmap?.recycle()
        sourceVideoFrames.forEach { if (!it.isRecycled) it.recycle() }
    }
}
