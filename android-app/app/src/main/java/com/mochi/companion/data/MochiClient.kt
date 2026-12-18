package com.mochi.companion.data

import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.withContext
import okhttp3.ConnectionPool
import okhttp3.FormBody
import okhttp3.MediaType.Companion.toMediaType
import okhttp3.MultipartBody
import okhttp3.OkHttpClient
import okhttp3.Request
import okhttp3.RequestBody
import okio.BufferedSink
import org.json.JSONObject
import java.io.IOException
import java.net.DatagramPacket
import java.net.DatagramSocket
import java.net.InetAddress
import java.util.concurrent.TimeUnit

class MochiClient {
    private val http = OkHttpClient.Builder()
        .connectionPool(ConnectionPool(0, 1, TimeUnit.SECONDS))
        .connectTimeout(3500, TimeUnit.MILLISECONDS)
        .readTimeout(5000, TimeUnit.MILLISECONDS)
        .writeTimeout(5000, TimeUnit.MILLISECONDS)
        .retryOnConnectionFailure(true)
        .build()

    private val otaHttp = OkHttpClient.Builder()
        .connectTimeout(5000, TimeUnit.MILLISECONDS)
        .readTimeout(45000, TimeUnit.MILLISECONDS)
        .writeTimeout(45000, TimeUnit.MILLISECONDS)
        .build()

    private var udpSocket: DatagramSocket? = null
    private var cachedUdpHost: String? = null
    private var cachedUdpAddress: InetAddress? = null

    private fun normalizeBaseUrl(host: String): String {
        val h = host.trim().removePrefix("http://").removePrefix("https://").trimEnd('/')
        return "http://$h"
    }

    suspend fun fetchStatus(host: String): Result<MochiStatus> = withContext(Dispatchers.IO) {
        runCatching {
            val req = Request.Builder()
                .url("${normalizeBaseUrl(host)}/api/status")
                .header("Connection", "close")
                .get()
                .build()
            http.newCall(req).execute().use { resp ->
                if (!resp.isSuccessful) throw IOException("HTTP ${resp.code}")
                val body = resp.body?.string() ?: throw IOException("Empty body")
                val j = JSONObject(body)
                MochiStatus(
                    emotion = j.optInt("emotion", 0),
                    autoDemo = j.optBoolean("autoDemo", false),
                    living = j.optBoolean("living", true),
                    demoMs = j.optInt("demoMs", 4000),
                    hungryMin = j.optInt("hungryMin", 2),
                    contrast = j.optInt("contrast", 200),
                    flip = j.optBoolean("flip", false),
                    wifiLowPwr = j.optBoolean("wifiLowPwr", true),
                    wifiOn = j.optBoolean("wifiOn", true),
                    touchMode = j.optInt("touchMode", 0),
                    imuMode = j.optInt("imuMode", 0),
                    deskActive = j.optBoolean("deskActive", true),
                    clockActive = j.optBoolean("clockActive", false),
                    botName = j.optString("botName", "MOCHI"),
                    userName = j.optString("userName", ""),
                    modeId = j.optInt("modeId", 0),
                    bestJump = j.optInt("bestJump", 0),
                    bestReflex = j.optInt("bestReflex", 0),
                    bestFlappy = j.optInt("bestFlappy", 0),
                    bestStack = j.optInt("bestStack", 0),
                    bestBreakout = j.optInt("bestBreakout", 0),
                    bestSpace = j.optInt("bestSpace", 0),
                    battPresent = j.optBoolean("battPresent", false),
                    battMv = j.optInt("battMv", 0),
                    battPct = j.optInt("battPct", 0),
                    battState = j.optString("battState", "Not Wired"),
                    udpPort = j.optInt("udpPort", 4210),
                    udpRx = j.optLong("udpRx", 0L),
                    udpLost = j.optLong("udpLost", 0L),
                    udpBuf = j.optInt("udpBuf", 0),
                    udpBufCap = j.optInt("udpBufCap", 24),
                    pomodoroActive = j.optBoolean("pomodoroActive", false),
                    pomodoroSec = j.optLong("pomodoroSec", 0L),
                    imu = j.optBoolean("imu", false),
                    mode = j.optString("mode", "STA"),
                    ip = j.optString("ip", "--"),
                    rssi = j.optInt("rssi", 0),
                    cpuMhz = j.optInt("cpuMhz", 80),
                    heap = j.optLong("heap", 0L),
                    uptime = j.optLong("uptime", 0L),
                    fw = j.optString("fw", "--")
                )
            }
        }
    }

    suspend fun postForm(host: String, path: String, params: Map<String, String>): Result<String> =
        withContext(Dispatchers.IO) {
            runCatching {
                val form = FormBody.Builder()
                params.forEach { (k, v) -> form.add(k, v) }
                val req = Request.Builder()
                    .url("${normalizeBaseUrl(host)}$path")
                    .header("Connection", "close")
                    .post(form.build())
                    .build()
                http.newCall(req).execute().use { resp ->
                    val text = resp.body?.string().orEmpty()
                    if (!resp.isSuccessful) throw IOException(text.ifEmpty { "HTTP ${resp.code}" })
                    text
                }
            }
        }

    suspend fun sendBitmapXbm(host: String, frame1024: ByteArray): Result<String> {
        val hex = StringBuilder(2048)
        for (i in 0 until 1024) {
            val b = frame1024[i].toInt() and 0xFF
            hex.append(HEX_CHARS[b ushr 4])
            hex.append(HEX_CHARS[b and 0x0F])
        }
        return postForm(host, "/api/bitmap", mapOf("hex" to hex.toString()))
    }

    suspend fun clearBitmap(host: String): Result<String> =
        postForm(host, "/api/bitmap", mapOf("clear" to "1"))

    suspend fun fetchWifiList(host: String): Result<Pair<List<String>, String>> =
        withContext(Dispatchers.IO) {
            runCatching {
                val req = Request.Builder()
                    .url("${normalizeBaseUrl(host)}/api/wifi/list")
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
            }
        }

    suspend fun addWifi(host: String, ssid: String, pass: String, reboot: Boolean): Result<String> =
        postForm(
            host,
            "/api/wifi/add",
            mapOf("ssid" to ssid, "pass" to pass, "reboot" to if (reboot) "1" else "0")
        )

    suspend fun deleteWifi(host: String, index: Int): Result<String> =
        postForm(host, "/api/wifi/delete", mapOf("index" to index.toString()))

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
    }
}
