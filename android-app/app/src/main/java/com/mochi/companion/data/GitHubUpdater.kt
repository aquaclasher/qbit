package com.mochi.companion.data

import android.content.Context
import android.content.Intent
import androidx.core.content.FileProvider
import com.mochi.companion.BuildConfig
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.withContext
import okhttp3.OkHttpClient
import okhttp3.Request
import org.json.JSONObject
import java.io.File
import java.io.IOException
import java.util.concurrent.TimeUnit

class GitHubUpdater {
    private val http = OkHttpClient.Builder()
        .connectTimeout(8000, TimeUnit.MILLISECONDS)
        .readTimeout(30000, TimeUnit.MILLISECONDS)
        .followRedirects(true)
        .build()

    suspend fun checkLatestRelease(
        ownerRepo: String,
        currentFirmwareVersion: String
    ): Result<ReleaseInfo> = withContext(Dispatchers.IO) {
        runCatching {
            val cleaned = ownerRepo.trim().removePrefix("https://github.com/").trim('/')
            require(cleaned.contains('/')) { "Enter repo as owner/repo" }
            val req = Request.Builder()
                .url("https://api.github.com/repos/$cleaned/releases/latest")
                .header("Accept", "application/vnd.github+json")
                .header("User-Agent", "MochiCompanion/${BuildConfig.VERSION_NAME}")
                .build()
            http.newCall(req).execute().use { resp ->
                if (resp.code == 404) throw IOException("No published GitHub release yet")
                if (!resp.isSuccessful) throw IOException("GitHub HTTP ${resp.code}")
                val json = JSONObject(resp.body?.string() ?: throw IOException("Empty response"))
                val tag = json.optString("tag_name", "")
                val notes = json.optString("body", "")
                val assets = json.optJSONArray("assets")

                var apkUrl: String? = null
                var apkName: String? = null
                var binUrl: String? = null
                var binName: String? = null

                if (assets != null) {
                    for (i in 0 until assets.length()) {
                        val a = assets.getJSONObject(i)
                        val name = a.optString("name", "")
                        val dl = a.optString("browser_download_url", "")
                        if (name.endsWith(".apk", ignoreCase = true) && apkUrl == null) {
                            apkUrl = dl
                            apkName = name
                        } else if (name.endsWith(".bin", ignoreCase = true) && binUrl == null) {
                            binUrl = dl
                            binName = name
                        }
                    }
                }

                val hasAppUpdate = apkUrl != null && isNewerSemver(tag, BuildConfig.VERSION_NAME)
                val hasFwUpdate = binUrl != null &&
                    currentFirmwareVersion != "--" &&
                    isNewerSemver(tag, currentFirmwareVersion)

                ReleaseInfo(
                    tagName = tag,
                    apkUrl = apkUrl,
                    apkName = apkName,
                    fwBinUrl = binUrl,
                    fwBinName = binName,
                    notes = notes,
                    hasAppUpdate = hasAppUpdate,
                    hasFirmwareUpdate = hasFwUpdate
                )
            }
        }
    }

    suspend fun downloadBytes(url: String, onProgress: (Float) -> Unit): Result<ByteArray> =
        withContext(Dispatchers.IO) {
            runCatching {
                val req = Request.Builder()
                    .url(url)
                    .header("User-Agent", "MochiCompanion/${BuildConfig.VERSION_NAME}")
                    .build()
                http.newCall(req).execute().use { resp ->
                    if (!resp.isSuccessful) throw IOException("Download failed (${resp.code})")
                    val body = resp.body ?: throw IOException("Empty download body")
                    val total = body.contentLength()
                    val stream = body.byteStream()
                    val out = java.io.ByteArrayOutputStream()
                    val buf = ByteArray(8192)
                    var readTotal = 0L
                    while (true) {
                        val n = stream.read(buf)
                        if (n <= 0) break
                        out.write(buf, 0, n)
                        readTotal += n
                        if (total > 0) onProgress(readTotal.toFloat() / total.toFloat())
                    }
                    onProgress(1f)
                    out.toByteArray()
                }
            }
        }

    suspend fun downloadAndInstallApk(
        context: Context,
        apkUrl: String,
        apkName: String,
        onProgress: (Float) -> Unit
    ): Result<Unit> = withContext(Dispatchers.IO) {
        val bytes = downloadBytes(apkUrl, onProgress).getOrElse { return@withContext Result.failure(it) }
        runCatching {
            val dir = File(context.cacheDir, "updates").apply { mkdirs() }
            val outFile = File(dir, apkName.ifEmpty { "MochiCompanion-update.apk" })
            outFile.writeBytes(bytes)
            val uri = FileProvider.getUriForFile(
                context,
                "${context.packageName}.fileprovider",
                outFile
            )
            val intent = Intent(Intent.ACTION_VIEW).apply {
                setDataAndType(uri, "application/vnd.android.package-archive")
                addFlags(Intent.FLAG_ACTIVITY_NEW_TASK or Intent.FLAG_GRANT_READ_URI_PERMISSION)
            }
            context.startActivity(intent)
        }
    }

    companion object {
        fun isNewerSemver(candidateRaw: String, currentRaw: String): Boolean {
            val cand = parseSemver(candidateRaw) ?: return false
            val cur = parseSemver(currentRaw) ?: return false
            for (i in 0 until 3) {
                if (cand[i] > cur[i]) return true
                if (cand[i] < cur[i]) return false
            }
            return false
        }

        fun isAtLeastSemver(candidateRaw: String, minRaw: String): Boolean {
            val cand = parseSemver(candidateRaw) ?: return false
            val minV = parseSemver(minRaw) ?: return false
            for (i in 0 until 3) {
                if (cand[i] > minV[i]) return true
                if (cand[i] < minV[i]) return false
            }
            return true
        }

        private fun parseSemver(raw: String): IntArray? {
            val cleaned = raw.trim().removePrefix("v").removePrefix("V").substringBefore('-')
            val parts = cleaned.split('.')
            if (parts.isEmpty()) return null
            val nums = IntArray(3)
            for (i in 0 until minOf(3, parts.size)) {
                nums[i] = parts[i].filter { it.isDigit() }.toIntOrNull() ?: return null
            }
            return nums
        }
    }
}
