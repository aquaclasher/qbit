package com.mochi.companion.data

import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.sync.Mutex
import kotlinx.coroutines.sync.withLock
import kotlinx.coroutines.withContext
import okhttp3.ConnectionPool
import okhttp3.FormBody
import okhttp3.MediaType.Companion.toMediaType
import okhttp3.MultipartBody
import okhttp3.OkHttpClient
import okhttp3.Request
import okhttp3.RequestBody
import okhttp3.RequestBody.Companion.toRequestBody
import okio.BufferedSink
import org.json.JSONObject
import java.io.IOException
import java.net.DatagramPacket
import java.net.DatagramSocket
import java.net.Inet4Address
import java.net.InetAddress
import java.util.concurrent.TimeUnit

class MochiClient {
    private val http = OkHttpClient.Builder()
        .connectionPool(ConnectionPool(0, 1, TimeUnit.SECONDS))
        .connectTimeout(4000, TimeUnit.MILLISECONDS)
        .readTimeout(5500, TimeUnit.MILLISECONDS)
        .writeTimeout(5500, TimeUnit.MILLISECONDS)
        .retryOnConnectionFailure(false)
        .build()

    private val otaHttp = OkHttpClient.Builder()
        .connectTimeout(5000, TimeUnit.MILLISECONDS)
        .readTimeout(45000, TimeUnit.MILLISECONDS)
        .writeTimeout(45000, TimeUnit.MILLISECONDS)
        .build()

    private val scanHttp = http.newBuilder()
        .readTimeout(12_000, TimeUnit.MILLISECONDS)
        .build()

    private val lanHttpMutex = Mutex()
    private var udpSocket: DatagramSocket? = null
    private var cachedUdpHost: String? = null
    private var cachedUdpAddress: InetAddress? = null
    private var cachedHttpHost: String? = null
    private var cachedHttpIp: String? = null
    private var cachedHttpResolvedMs: Long = 0L

    @Volatile
    var lastLanRttMs: Int = -1
        private set

    private fun normalizeBaseUrl(host: String): String {
        val h = host.trim().removePrefix("http://").removePrefix("https://").trimEnd('/')
        return "http://$h"
    }

    private fun resolveHttpBaseUrl(host: String): String {
        val clean = host.trim().removePrefix("http://").removePrefix("https://").trimEnd('/')
        val hostPart = clean.substringBefore('/')
        val hostname = hostPart.substringBefore(':')
        val portPart = if (':' in hostPart) ":" + hostPart.substringAfter(':') else ""
        if (hostname.isEmpty()) return "http://$clean"
        val now = System.currentTimeMillis()
        if (hostname == cachedHttpHost && cachedHttpIp != null && (now - cachedHttpResolvedMs) < 60_000L) {
            return "http://$cachedHttpIp$portPart"
        }
        val ip = runCatching {
            val all = InetAddress.getAllByName(hostname)
            (all.firstOrNull { it is Inet4Address } ?: all.firstOrNull())?.hostAddress
        }.getOrNull()
        return if (!ip.isNullOrBlank()) {
            cachedHttpHost = hostname
            cachedHttpIp = ip
            cachedHttpResolvedMs = now
            "http://$ip$portPart"
        } else {
            "http://$clean"
        }
    }

    suspend fun fetchStatus(host: String): Result<MochiStatus> = withContext(Dispatchers.IO) {
        lanHttpMutex.withLock {
            runCatching {
                val req = Request.Builder()
                    .url("${resolveHttpBaseUrl(host)}/api/status")
                    .header("Connection", "close")
                    .get()
                    .build()
                val t0 = System.nanoTime()
                http.newCall(req).execute().use { resp ->
                    if (!resp.isSuccessful) throw IOException("HTTP ${resp.code}")
                    val body = resp.body?.string() ?: throw IOException("Empty body")
                    lastLanRttMs = ((System.nanoTime() - t0) / 1_000_000L).toInt().coerceIn(1, 9999)
                    parseMochiStatusJson(body)
                }
            }.onFailure {
                cachedHttpIp = null
            }
        }
    }

    suspend fun postForm(host: String, path: String, params: Map<String, String>): Result<String> =
        withContext(Dispatchers.IO) {
            lanHttpMutex.withLock {
                runCatching {
                    val form = FormBody.Builder()
                    params.forEach { (k, v) -> form.add(k, v) }
                    val req = Request.Builder()
                        .url("${resolveHttpBaseUrl(host)}$path")
                        .header("Connection", "close")
                        .post(form.build())
                        .build()
                    http.newCall(req).execute().use { resp ->
                        val text = resp.body?.string().orEmpty()
                        if (!resp.isSuccessful) throw IOException(text.ifEmpty { "HTTP ${resp.code}" })
                        text
                    }
                }.onFailure {
                    cachedHttpIp = null
                }
            }
        }

    suspend fun sendBitmapXbm(host: String, frame1024: ByteArray): Result<String> =
        postForm(host, "/api/bitmap", mapOf("hex" to frameToHex(frame1024)))

    suspend fun clearBitmap(host: String): Result<String> =
        postForm(host, "/api/bitmap", mapOf("clear" to "1"))

    suspend fun fetchWifiList(host: String): Result<Pair<List<String>, String>> =
        withContext(Dispatchers.IO) {
            lanHttpMutex.withLock {
                runCatching {
                    val req = Request.Builder()
                        .url("${resolveHttpBaseUrl(host)}/api/wifi/list")
                        .header("Connection", "close")
                        .get()
                        .build()
                    http.newCall(req).execute().use { resp ->
                        if (!resp.isSuccessful) throw IOException("HTTP ${resp.code}")
                        val j = JSONObject(resp.body?.string() ?: "{}")
                        val active = j.optString("active", "")
                        val arr = j.optJSONArray("ssids")
                        val list = mutableListOf<String>()
                        if (arr != null) {
                            for (i in 0 until arr.length()) {
                                val s = arr.optString(i, "")
                                if (s.isNotEmpty()) list.add(s)
                            }
                        }
                        list.toList() to active
                    }
                }.onFailure {
                    cachedHttpIp = null
                }
            }
        }

    suspend fun scanWifiNetworks(host: String): Result<List<ScannedWifiNetwork>> =
        withContext(Dispatchers.IO) {
            lanHttpMutex.withLock {
                runCatching {
                    val req = Request.Builder()
                        .url("${resolveHttpBaseUrl(host)}/api/wifi/scan")
                        .header("Connection", "close")
                        .get()
                        .build()
                    scanHttp.newCall(req).execute().use { resp ->
                        if (!resp.isSuccessful) throw IOException("HTTP ${resp.code}")
                        val j = JSONObject(resp.body?.string() ?: "{}")
                        val arr = j.optJSONArray("networks")
                        val list = mutableListOf<ScannedWifiNetwork>()
                        if (arr != null) {
                            for (i in 0 until arr.length()) {
                                val o = arr.optJSONObject(i) ?: continue
                                val ssid = o.optString("ssid", "").trim()
                                if (ssid.isEmpty()) continue
                                list.add(
                                    ScannedWifiNetwork(
                                        ssid = ssid,
                                        rssi = o.optInt("rssi", -100),
                                        open = o.optBoolean("open", false)
                                    )
                                )
                            }
                        }
                        list.toList()
                    }
                }.onFailure {
                    cachedHttpIp = null
                }
            }
        }

    suspend fun fetchCloudConfig(host: String): Result<CloudConfig> =
        withContext(Dispatchers.IO) {
            lanHttpMutex.withLock {
                runCatching {
                    val req = Request.Builder()
                        .url("${resolveHttpBaseUrl(host)}/api/cloud")
                        .header("Connection", "close")
                        .get()
                        .build()
                    http.newCall(req).execute().use { resp ->
                        if (!resp.isSuccessful) throw IOException("HTTP ${resp.code}")
                        val j = JSONObject(resp.body?.string() ?: "{}")
                        CloudConfig(
                            enabled = j.optBoolean("enabled", false),
                            host = j.optString("host", ""),
                            port = j.optInt("port", 8883),
                            username = j.optString("user", ""),
                            password = "",
                            deviceId = j.optString("deviceId", "")
                        )
                    }
                }
            }
        }

    suspend fun saveCloudConfig(host: String, cfg: CloudConfig): Result<String> {
        val params = mutableMapOf(
            "enabled" to if (cfg.enabled) "1" else "0",
            "host" to cfg.host.trim(),
            "port" to cfg.port.coerceIn(1, 65535).toString(),
            "user" to cfg.username.trim(),
            "deviceId" to cfg.deviceId.trim()
        )
        if (cfg.password.isNotEmpty()) {
            params["pass"] = cfg.password
        }
        return postForm(host, "/api/cloud", params)
    }

    suspend fun addWifi(host: String, ssid: String, pass: String, reboot: Boolean): Result<String> =
        postForm(
            host,
            "/api/wifi/add",
            mapOf("ssid" to ssid, "pass" to pass, "reboot" to if (reboot) "1" else "0")
        )

    suspend fun deleteWifi(host: String, index: Int): Result<String> =
        postForm(host, "/api/wifi/delete", mapOf("index" to index.toString()))

    suspend fun fetchProvisionInfo(host: String): Result<ProvisionInfo> =
        withContext(Dispatchers.IO) {
            lanHttpMutex.withLock {
                runCatching {
                    val req = Request.Builder()
                        .url("${resolveHttpBaseUrl(host)}/api/provision/info")
                        .header("Connection", "close")
                        .get()
                        .build()
                    http.newCall(req).execute().use { resp ->
                        if (!resp.isSuccessful) throw IOException("HTTP ${resp.code}")
                        val j = JSONObject(resp.body?.string() ?: "{}")
                        ProvisionInfo(
                            deviceId = j.optString("device_id", ""),
                            claimCode = j.optString("claim_code", ""),
                            cloudHost = j.optString("cloud_host", AppPrefs.DEFAULT_CLOUD_HOST),
                            cloudPort = j.optInt("cloud_port", 8883),
                            provisioned = j.optBoolean("provisioned", false)
                        )
                    }
                }
            }
        }

    suspend fun resetCloudAccount(host: String): Result<String> =
        postForm(host, "/api/cloud/reset", emptyMap())

    suspend fun claimCloudAccount(
        claimUrl: String,
        deviceId: String,
        claimCode: String,
        username: String,
        password: String
    ): Result<ClaimResult> = withContext(Dispatchers.IO) {
        runCatching {
            val payload = JSONObject()
                .put("device_id", deviceId.trim())
                .put("claim_code", claimCode.trim().uppercase())
                .put("username", username.trim())
                .put("password", password)
                .toString()
            val req = Request.Builder()
                .url(claimUrl.trim())
                .post(payload.toRequestBody("application/json; charset=utf-8".toMediaType()))
                .header("Connection", "close")
                .build()
            scanHttp.newCall(req).execute().use { resp ->
                val rawBody = resp.body?.string().orEmpty()
                if (!resp.isSuccessful) {
                    val detail = runCatching { JSONObject(rawBody).optString("detail", "") }
                        .getOrDefault("")
                        .ifBlank { "HTTP ${resp.code}" }
                    throw IOException(detail)
                }
                val j = JSONObject(rawBody)
                ClaimResult(
                    deviceId = j.optString("device_id", deviceId),
                    username = j.optString("username", username),
                    broker = j.optString("broker", AppPrefs.DEFAULT_CLOUD_HOST),
                    port = j.optInt("port", 8883)
                )
            }
        }
    }

    suspend fun sendUdpControl(
        host: String,
        port: Int,
        x: Float,
        y: Float,
        tap: Boolean = false,
        center: Boolean = false
    ): Boolean = withContext(Dispatchers.IO) {
        runCatching {
            val addr = resolveHostCached(host) ?: return@runCatching false
            val ix = (x.coerceIn(-1f, 1f) * 100f).toInt().coerceIn(-100, 100).toByte()
            val iy = (y.coerceIn(-1f, 1f) * 100f).toInt().coerceIn(-100, 100).toByte()
            var flags = 0
            if (tap) flags = flags or 0x01
            if (center) flags = flags or 0x02
            val pktBuf = byteArrayOf(
                'M'.code.toByte(),
                'C'.code.toByte(),
                'H'.code.toByte(),
                'G'.code.toByte(),
                ix,
                iy,
                flags.toByte()
            )
            getOrOpenSocket().send(DatagramPacket(pktBuf, pktBuf.size, addr, port))
            true
        }.getOrDefault(false)
    }

    suspend fun sendUdpFrame(
        host: String,
        port: Int,
        frame1024: ByteArray,
        fps: Int = 12,
        seq: Int = 0,
        useBufferedHeader: Boolean = false
    ): Boolean =
        withContext(Dispatchers.IO) {
            runCatching {
                val addr = resolveHostCached(host) ?: return@runCatching false
                val pktBuf = if (useBufferedHeader) {
                    ByteArray(1030).also { buf ->
                        buf[0] = 'M'.code.toByte()
                        buf[1] = 'C'.code.toByte()
                        buf[2] = 'H'.code.toByte()
                        buf[3] = 'V'.code.toByte()
                        buf[4] = fps.coerceIn(4, 30).toByte()
                        buf[5] = (seq and 0xFF).toByte()
                        System.arraycopy(frame1024, 0, buf, 6, 1024)
                    }
                } else {
                    ByteArray(1028).also { buf ->
                        buf[0] = 'M'.code.toByte()
                        buf[1] = 'C'.code.toByte()
                        buf[2] = 'H'.code.toByte()
                        buf[3] = 'F'.code.toByte()
                        System.arraycopy(frame1024, 0, buf, 4, 1024)
                    }
                }
                val sock = getOrOpenSocket()
                sock.send(DatagramPacket(pktBuf, pktBuf.size, addr, port))
                true
            }.getOrDefault(false)
        }

    suspend fun sendUdpStop(host: String, port: Int) = withContext(Dispatchers.IO) {
        runCatching {
            val addr = resolveHostCached(host) ?: return@runCatching
            val stopBuf = byteArrayOf('M'.code.toByte(), 'C'.code.toByte(), 'H'.code.toByte(), 'S'.code.toByte())
            getOrOpenSocket().send(DatagramPacket(stopBuf, stopBuf.size, addr, port))
        }
    }

    fun invalidateUdpHostCache() {
        cachedUdpHost = null
        cachedUdpAddress = null
        cachedHttpHost = null
        cachedHttpIp = null
        cachedHttpResolvedMs = 0L
    }

    private fun resolveHostCached(host: String): InetAddress? {
        val clean = host.trim().removePrefix("http://").removePrefix("https://").substringBefore(':').trimEnd('/')
        if (clean.isEmpty()) return null
        if (clean != cachedUdpHost || cachedUdpAddress == null) {
            cachedUdpAddress = InetAddress.getByName(clean)
            cachedUdpHost = clean
        }
        return cachedUdpAddress
    }

    @Synchronized
    private fun getOrOpenSocket(): DatagramSocket {
        val cur = udpSocket
        if (cur != null && !cur.isClosed) return cur
        return DatagramSocket().also { udpSocket = it }
    }

    suspend fun uploadOtaFirmware(
        host: String,
        bytes: ByteArray,
        fileName: String,
        onProgress: (Float) -> Unit
    ): Result<String> = withContext(Dispatchers.IO) {
        runCatching {
            val progressBody = object : RequestBody() {
                override fun contentType() = "application/octet-stream".toMediaType()
                override fun contentLength(): Long = bytes.size.toLong()
                override fun writeTo(sink: BufferedSink) {
                    var offset = 0
                    val chunkSize = 4096
                    while (offset < bytes.size) {
                        val len = minOf(chunkSize, bytes.size - offset)
                        sink.write(bytes, offset, len)
                        offset += len
                        onProgress(offset.toFloat() / bytes.size.coerceAtLeast(1).toFloat())
                    }
                }
            }
            val multipart = MultipartBody.Builder()
                .setType(MultipartBody.FORM)
                .addFormDataPart("update", fileName, progressBody)
                .build()
            val req = Request.Builder()
                .url("${normalizeBaseUrl(host)}/api/ota")
                .post(multipart)
                .build()
            otaHttp.newCall(req).execute().use { resp ->
                val text = resp.body?.string().orEmpty()
                if (!resp.isSuccessful) throw IOException(text.ifEmpty { "OTA HTTP ${resp.code}" })
                text
            }
        }
    }

    companion object {
        private val HEX_CHARS = "0123456789ABCDEF".toCharArray()

        fun frameToHex(frame1024: ByteArray): String {
            val hex = StringBuilder(2048)
            for (i in 0 until 1024) {
                val b = frame1024[i].toInt() and 0xFF
                hex.append(HEX_CHARS[b ushr 4])
                hex.append(HEX_CHARS[b and 0x0F])
            }
            return hex.toString()
        }
    }
}
