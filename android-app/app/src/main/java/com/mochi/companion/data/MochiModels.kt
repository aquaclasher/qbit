package com.mochi.companion.data

import org.json.JSONObject

enum class OledTint(val label: String, val colorHex: Long) {
    WHITE("OLED White", 0xFFF1F5F9L),
    CYAN("Ice Cyan", 0xFF67E8F9L),
    BLUE("SH1106 Blue", 0xFF60A5FAL)
}

enum class TransportMode {
    OFFLINE,
    LAN,
    CLOUD
}

data class CloudConfig(
    val enabled: Boolean = false,
    val host: String = "",
    val port: Int = 8883,
    val username: String = "",
    val password: String = "",
    val deviceId: String = "",
    val forceCloud: Boolean = false
)

data class ScannedWifiNetwork(
    val ssid: String,
    val rssi: Int,
    val open: Boolean
)

data class ProvisionInfo(
    val deviceId: String,
    val claimCode: String,
    val cloudHost: String,
    val cloudPort: Int,
    val provisioned: Boolean
)

data class ClaimResult(
    val deviceId: String,
    val username: String,
    val broker: String,
    val port: Int
)

data class EmotionItem(
    val id: Int,
    val name: String,
    val badge: String
)

val MOCHI_EMOTIONS = listOf(
    EmotionItem(0, "Idle", "o_o"),
    EmotionItem(1, "Happy", "^_^"),
    EmotionItem(2, "Angry", ">_<"),
    EmotionItem(3, "Sus", "-_-"),
    EmotionItem(4, "Love", "<3"),
    EmotionItem(5, "Surprised", "O_O"),
    EmotionItem(6, "Dizzy", "@_@"),
    EmotionItem(7, "Sleepy", "Zzz"),
    EmotionItem(8, "Crying", "T_T"),
    EmotionItem(9, "Wink", "^_-"),
    EmotionItem(10, "Shy", "//_//"),
    EmotionItem(11, "Hungry", ":o")
)

data class MochiStatus(
    val emotion: Int = 0,
    val autoDemo: Boolean = false,
    val living: Boolean = true,
    val demoMs: Int = 4000,
    val hungryMin: Int = 2,
    val waterMin: Int = 0,
    val contrast: Int = 200,
    val flip: Boolean = false,
    val wifiLowPwr: Boolean = true,
    val wifiOn: Boolean = true,
    val touchMode: Int = 0,
    val imuMode: Int = 0,
    val deskActive: Boolean = true,
    val clockActive: Boolean = false,
    val botName: String = "MOCHI",
    val userName: String = "",
    val modeId: Int = 0,
    val bestJump: Int = 0,
    val bestReflex: Int = 0,
    val bestFlappy: Int = 0,
    val bestStack: Int = 0,
    val bestBreakout: Int = 0,
    val bestSpace: Int = 0,
    val battPresent: Boolean = false,
    val battMv: Int = 0,
    val battPct: Int = 0,
    val battState: String = "Not Wired",
    val battCal: Float = 1.0f,
    val udpPort: Int = 4210,
    val udpRx: Long = 0L,
    val udpLost: Long = 0L,
    val udpBuf: Int = 0,
    val udpBufCap: Int = 24,
    val pomodoroActive: Boolean = false,
    val pomodoroBreak: Boolean = false,
    val pomodoroSec: Long = 0,
    val karaoke: Boolean = false,
    val imu: Boolean = false,
    val mode: String = "OFFLINE",
    val ip: String = "--",
    val rssi: Int = 0,
    val cpuMhz: Int = 80,
    val heap: Long = 0,
    val uptime: Long = 0,
    val fw: String = "--",
    val cloudEn: Boolean = false,
    val cloudOk: Boolean = false,
    val deviceId: String = ""
)

fun parseMochiStatusJson(body: String): MochiStatus {
    val j = JSONObject(body)
    return MochiStatus(
        emotion = j.optInt("emotion", 0),
        autoDemo = j.optBoolean("autoDemo", false),
        living = j.optBoolean("living", true),
        demoMs = j.optInt("demoMs", 4000),
        hungryMin = j.optInt("hungryMin", 2),
        waterMin = j.optInt("waterMin", 0),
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
        battCal = j.optDouble("battCal", 1.0).toFloat(),
        udpPort = j.optInt("udpPort", 4210),
        udpRx = j.optLong("udpRx", 0L),
        udpLost = j.optLong("udpLost", 0L),
        udpBuf = j.optInt("udpBuf", 0),
        udpBufCap = j.optInt("udpBufCap", 24),
        pomodoroActive = j.optBoolean("pomodoroActive", false),
        pomodoroBreak = j.optBoolean("pomodoroBreak", false),
        pomodoroSec = j.optLong("pomodoroSec", 0L),
        karaoke = j.optBoolean("karaoke", false),
        imu = j.optBoolean("imu", false),
        mode = j.optString("mode", "STA"),
        ip = j.optString("ip", "--"),
        rssi = j.optInt("rssi", 0),
        cpuMhz = j.optInt("cpuMhz", 80),
        heap = j.optLong("heap", 0L),
        uptime = j.optLong("uptime", 0L),
        fw = j.optString("fw", "--"),
        cloudEn = j.optBoolean("cloudEn", false),
        cloudOk = j.optBoolean("cloudOk", false),
        deviceId = j.optString("deviceId", "")
    )
}

data class DiscoveredDevice(
    val serviceName: String,
    val host: String,
    val port: Int
)

enum class VaultItemType {
    STICKER,
    CLIP
}

data class VaultItem(
    val id: String,
    val name: String,
    val type: VaultItemType,
    val fps: Int,
    val frameCount: Int,
    val createdAtMs: Long,
    val previewFrame: ByteArray
)

data class ReleaseInfo(
    val tagName: String,
    val apkUrl: String?,
    val apkName: String?,
    val fwBinUrl: String?,
    val fwBinName: String?,
    val notes: String,
    val hasAppUpdate: Boolean,
    val hasFirmwareUpdate: Boolean
)
