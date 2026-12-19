package com.mochi.companion.data

import android.os.Build
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.Job
import kotlinx.coroutines.delay
import kotlinx.coroutines.isActive
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext
import java.io.ByteArrayOutputStream
import java.io.DataInputStream
import java.io.EOFException
import java.io.IOException
import java.io.OutputStream
import java.net.InetSocketAddress
import java.util.concurrent.atomic.AtomicInteger
import javax.net.ssl.SNIHostName
import javax.net.ssl.SSLSocket
import javax.net.ssl.SSLSocketFactory

/**
 * Lightweight pure-Kotlin MQTT 3.1.1 over TLS (port 8883) client with SNI support
 * for HiveMQ Cloud Serverless or any standard TLS MQTT broker.
 */
class MochiCloudClient(
    private val onBrokerStateChanged: (connected: Boolean, detail: String) -> Unit,
    private val onBotOnlineChanged: (online: Boolean) -> Unit,
    private val onStatusJson: (json: String) -> Unit
) {
    private val packetIdGen = AtomicInteger(1)
    private val writeLock = Any()

    @Volatile
    var isBrokerConnected: Boolean = false
        private set

    @Volatile
    private var activeConfig: CloudConfig? = null

    @Volatile
    private var activeSocket: SSLSocket? = null

    @Volatile
    private var activeOut: OutputStream? = null

    private var sessionJob: Job? = null

    fun connect(config: CloudConfig, scope: CoroutineScope) {
        val cleanHost = config.host.trim()
        val cleanId = config.deviceId.trim()
        if (!config.enabled || cleanHost.isEmpty() || cleanId.isEmpty()) {
            disconnect("Disabled")
            return
        }
        val normalized = config.copy(host = cleanHost, deviceId = cleanId)
        val sameRunning = sessionJob?.isActive == true && activeConfig == normalized
        if (sameRunning) return

        disconnect("Connecting...")
        activeConfig = normalized

        sessionJob = scope.launch(Dispatchers.IO) {
            var backoffMs = 3000L
            while (isActive) {
                val cfg = activeConfig ?: break
                var sock: SSLSocket? = null
                var pinger: Job? = null
                try {
                    withContext(Dispatchers.Main) {
                        onBrokerStateChanged(false, "Connecting TLS...")
                    }

                    val factory = SSLSocketFactory.getDefault() as SSLSocketFactory
                    val sslSock = factory.createSocket() as SSLSocket
                    sock = sslSock
                    sslSock.connect(InetSocketAddress(cfg.host, cfg.port), 6000)
                    sslSock.soTimeout = 70000
                    val params = sslSock.sslParameters
                    if (Build.VERSION.SDK_INT >= 24) {
                        params.serverNames = listOf(SNIHostName(cfg.host))
                    }
                    params.endpointIdentificationAlgorithm = "HTTPS"
                    sslSock.sslParameters = params
                    sslSock.startHandshake()

                    val inp = DataInputStream(sslSock.inputStream)
                    val out = sslSock.outputStream
                    synchronized(writeLock) {
                        activeSocket = sslSock
                        activeOut = out
                    }

                    val clientId = "qbit-app-${(System.currentTimeMillis() and 0xFFFF).toString(16)}"
                    sendConnectPacket(out, clientId, cfg.username, cfg.password)
                    val connack = readPacket(inp)
                    val type = connack.header and 0xF0
                    if (type != 0x20 || connack.payload.size < 2 || connack.payload[1].toInt() != 0) {
                        val rc = connack.payload.getOrNull(1)?.toInt() ?: -1
                        throw IOException("Broker refused login (rc=$rc)")
                    }

                    val statusTopic = "qbit/${cfg.deviceId}/status"
                    val onlineTopic = "qbit/${cfg.deviceId}/online"
                    sendSubscribePacket(out, nextPacketId(), listOf(statusTopic, onlineTopic))

                    isBrokerConnected = true
                    backoffMs = 3000L
                    withContext(Dispatchers.Main) {
                        onBrokerStateChanged(true, "Cloud Ready (Waiting for Bot)")
                    }

                    pinger = launch {
                        while (isActive) {
                            delay(28000L)
                            synchronized(writeLock) {
                                val cur = activeOut ?: return@synchronized
                                runCatching {
                                    cur.write(byteArrayOf(0xC0.toByte(), 0x00))
                                    cur.flush()
                                }
                            }
                        }
                    }

                    while (isActive) {
                        val pkt = readPacket(inp)
                        val pType = pkt.header and 0xF0
                        if (pType == 0x30) {
                            handlePublishPacket(pkt.header, pkt.payload)
                        }
                    }
                } catch (err: Exception) {
                    isBrokerConnected = false
                    synchronized(writeLock) {
                        activeOut = null
                        activeSocket = null
                    }
                    runCatching { sock?.close() }
                    pinger?.cancel()
                    if (!isActive) break
                    val reason = err.message?.take(48) ?: "Disconnected"
                    withContext(Dispatchers.Main) {
                        onBrokerStateChanged(false, "Retry: $reason")
                        onBotOnlineChanged(false)
                    }
                    delay(backoffMs)
                    backoffMs = (backoffMs * 2L).coerceAtMost(15000L)
                } finally {
                    pinger?.cancel()
                    runCatching { sock?.close() }
                }
            }
        }
    }

    fun disconnect(reason: String = "Disconnected") {
        sessionJob?.cancel()
        sessionJob = null
        activeConfig = null
        isBrokerConnected = false
        val sock = synchronized(writeLock) {
            activeOut = null
            activeSocket.also { activeSocket = null }
        }
        runCatching { sock?.close() }
        onBotOnlineChanged(false)
        onBrokerStateChanged(false, reason)
    }

    suspend fun publishCommand(cmdPayload: String): Boolean = withContext(Dispatchers.IO) {
        val cfg = activeConfig ?: return@withContext false
        if (!isBrokerConnected) return@withContext false
        val topic = "qbit/${cfg.deviceId}/cmd"
        val topicBytes = topic.toByteArray(Charsets.UTF_8)
        val bodyBytes = cmdPayload.toByteArray(Charsets.UTF_8)
        val varLen = 2 + topicBytes.size + bodyBytes.size
        val pkt = ByteArrayOutputStream(varLen + 5)
        pkt.write(0x30)
        writeRemainingLength(pkt, varLen)
        writeUtf8Bytes(pkt, topicBytes)
        pkt.write(bodyBytes)
        val bytes = pkt.toByteArray()

        synchronized(writeLock) {
            val out = activeOut ?: return@synchronized false
            runCatching {
                out.write(bytes)
                out.flush()
                true
            }.getOrDefault(false)
        }
    }

    private suspend fun handlePublishPacket(header: Int, payload: ByteArray) {
        if (payload.size < 2) return
        val qos = (header ushr 1) and 0x03
        val tLen = ((payload[0].toInt() and 0xFF) shl 8) or (payload[1].toInt() and 0xFF)
        var offset = 2
        if (offset + tLen > payload.size) return
        val topic = String(payload, offset, tLen, Charsets.UTF_8)
        offset += tLen

        if (qos > 0) {
            if (offset + 2 > payload.size) return
            val pidHi = payload[offset]
            val pidLo = payload[offset + 1]
            offset += 2
            if (qos == 1) {
                synchronized(writeLock) {
                    runCatching {
                        activeOut?.write(byteArrayOf(0x40, 0x02, pidHi, pidLo))
                        activeOut?.flush()
                    }
                }
            }
        }

        val body = String(payload, offset, payload.size - offset, Charsets.UTF_8)
        withContext(Dispatchers.Main) {
            when {
                topic.endsWith("/online") -> onBotOnlineChanged(body.trim() == "1")
                topic.endsWith("/status") -> {
                    onBotOnlineChanged(true)
                    onStatusJson(body)
                }
            }
        }
    }

    private fun sendConnectPacket(
        out: OutputStream,
        clientId: String,
        username: String,
        password: String
    ) {
        val cidBytes = clientId.toByteArray(Charsets.UTF_8)
        val hasUser = username.isNotEmpty()
        val hasPass = hasUser && password.isNotEmpty()
        val userBytes = if (hasUser) username.toByteArray(Charsets.UTF_8) else ByteArray(0)
        val passBytes = if (hasPass) password.toByteArray(Charsets.UTF_8) else ByteArray(0)

        var flags = 0x02 // clean session
        if (hasUser) flags = flags or 0x80
        if (hasPass) flags = flags or 0x40

        val body = ByteArrayOutputStream(64)
        // Protocol Name "MQTT", Level 4 (3.1.1)
        body.write(0x00)
        body.write(0x04)
        body.write('M'.code)
        body.write('Q'.code)
        body.write('T'.code)
        body.write('T'.code)
        body.write(0x04)
        body.write(flags)
        body.write(0x00)
        body.write(45) // KeepAlive 45s
        writeUtf8Bytes(body, cidBytes)
        if (hasUser) writeUtf8Bytes(body, userBytes)
        if (hasPass) writeUtf8Bytes(body, passBytes)

        val content = body.toByteArray()
        val frame = ByteArrayOutputStream(content.size + 5)
        frame.write(0x10)
        writeRemainingLength(frame, content.size)
        frame.write(content)

        synchronized(writeLock) {
            out.write(frame.toByteArray())
            out.flush()
        }
    }

    private fun sendSubscribePacket(out: OutputStream, packetId: Int, topics: List<String>) {
        val body = ByteArrayOutputStream(96)
        body.write((packetId ushr 8) and 0xFF)
        body.write(packetId and 0xFF)
        topics.forEach { t ->
            writeUtf8Bytes(body, t.toByteArray(Charsets.UTF_8))
            body.write(0x00) // QoS 0
        }
        val content = body.toByteArray()
        val frame = ByteArrayOutputStream(content.size + 5)
        frame.write(0x82)
        writeRemainingLength(frame, content.size)
        frame.write(content)

        synchronized(writeLock) {
            out.write(frame.toByteArray())
            out.flush()
        }
    }

    private fun nextPacketId(): Int {
        val v = packetIdGen.getAndIncrement() and 0xFFFF
        return if (v == 0) 1 else v
    }

    private data class RawMqttPacket(val header: Int, val payload: ByteArray)

    private fun readPacket(inp: DataInputStream): RawMqttPacket {
        val header = inp.readUnsignedByte()
        val remLen = readRemainingLength(inp)
        if (remLen < 0 || remLen > 32768) {
            throw IOException("Invalid MQTT frame size: $remLen")
        }
        val buf = ByteArray(remLen)
        inp.readFully(buf)
        return RawMqttPacket(header, buf)
    }

    private fun readRemainingLength(inp: DataInputStream): Int {
        var multiplier = 1
        var value = 0
        var count = 0
        while (true) {
            val encoded = inp.read()
            if (encoded < 0) throw EOFException("MQTT stream closed")
            value += (encoded and 127) * multiplier
            if ((encoded and 128) == 0) break
            multiplier *= 128
            count++
            if (count > 3) throw IOException("Malformed MQTT Remaining Length")
        }
        return value
    }

    private fun writeRemainingLength(out: ByteArrayOutputStream, lenIn: Int) {
        var len = lenIn
        do {
            var digit = len % 128
            len /= 128
            if (len > 0) digit = digit or 128
            out.write(digit)
        } while (len > 0)
    }

    private fun writeUtf8Bytes(out: ByteArrayOutputStream, bytes: ByteArray) {
        out.write((bytes.size ushr 8) and 0xFF)
        out.write(bytes.size and 0xFF)
        out.write(bytes)
    }

    companion object {
        /**
         * Stateless one-shot TLS MQTT publish used by the zero-polling Song Sniffer
         * when the app UI is closed and local Wi-Fi isn't reachable.
         */
        suspend fun publishOneShot(config: CloudConfig, cmdPayload: String): Boolean =
            withContext(Dispatchers.IO) {
                val host = config.host.trim()
                val devId = config.deviceId.trim()
                if (!config.enabled || host.isEmpty() || devId.isEmpty()) return@withContext false
                var sock: SSLSocket? = null
                try {
                    val factory = SSLSocketFactory.getDefault() as SSLSocketFactory
                    val sslSock = factory.createSocket() as SSLSocket
                    sock = sslSock
                    sslSock.connect(InetSocketAddress(host, config.port), 5000)
                    sslSock.soTimeout = 5000
                    val params = sslSock.sslParameters
                    if (Build.VERSION.SDK_INT >= 24) {
                        params.serverNames = listOf(SNIHostName(host))
                    }
                    params.endpointIdentificationAlgorithm = "HTTPS"
                    sslSock.sslParameters = params
                    sslSock.startHandshake()

                    val inp = DataInputStream(sslSock.inputStream)
                    val out = sslSock.outputStream
                    val hasUser = config.username.isNotEmpty()
                    val hasPass = hasUser && config.password.isNotEmpty()
                    var flags = 0x02
                    if (hasUser) flags = flags or 0x80
                    if (hasPass) flags = flags or 0x40
                    val cidBytes = "qbit-snif-${(System.currentTimeMillis() and 0xFFFF).toString(16)}".toByteArray(Charsets.UTF_8)
                    val uBytes = if (hasUser) config.username.toByteArray(Charsets.UTF_8) else ByteArray(0)
                    val pBytes = if (hasPass) config.password.toByteArray(Charsets.UTF_8) else ByteArray(0)

                    val cBody = ByteArrayOutputStream(64)
                    cBody.write(byteArrayOf(0x00, 0x04, 'M'.code.toByte(), 'Q'.code.toByte(), 'T'.code.toByte(), 'T'.code.toByte(), 0x04, flags.toByte(), 0x00, 15))
                    writeUtf8Static(cBody, cidBytes)
                    if (hasUser) writeUtf8Static(cBody, uBytes)
                    if (hasPass) writeUtf8Static(cBody, pBytes)
                    val cBytes = cBody.toByteArray()
                    val cFrame = ByteArrayOutputStream(cBytes.size + 5)
                    cFrame.write(0x10)
                    writeRemLenStatic(cFrame, cBytes.size)
                    cFrame.write(cBytes)
                    out.write(cFrame.toByteArray())
                    out.flush()

                    val hdr = inp.readUnsignedByte()
                    val rem = inp.readUnsignedByte()
                    if ((hdr and 0xF0) != 0x20 || rem < 2) return@withContext false
                    inp.readUnsignedByte() // session present
                    if (inp.readUnsignedByte() != 0) return@withContext false

                    val tBytes = "qbit/$devId/cmd".toByteArray(Charsets.UTF_8)
                    val bBytes = cmdPayload.toByteArray(Charsets.UTF_8)
                    val vLen = 2 + tBytes.size + bBytes.size
                    val pub = ByteArrayOutputStream(vLen + 5)
                    pub.write(0x30)
                    writeRemLenStatic(pub, vLen)
                    writeUtf8Static(pub, tBytes)
                    pub.write(bBytes)
                    out.write(pub.toByteArray())
                    out.write(byteArrayOf(0xE0.toByte(), 0x00)) // DISCONNECT
                    out.flush()
                    true
                } catch (_: Exception) {
                    false
                } finally {
                    runCatching { sock?.close() }
                }
            }

        private fun writeRemLenStatic(out: ByteArrayOutputStream, lenIn: Int) {
            var len = lenIn
            do {
                var digit = len % 128
                len /= 128
                if (len > 0) digit = digit or 128
                out.write(digit)
            } while (len > 0)
        }

        private fun writeUtf8Static(out: ByteArrayOutputStream, bytes: ByteArray) {
            out.write((bytes.size ushr 8) and 0xFF)
            out.write(bytes.size and 0xFF)
            out.write(bytes)
        }
    }
}
