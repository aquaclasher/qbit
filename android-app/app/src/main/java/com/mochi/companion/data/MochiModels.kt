package com.mochi.companion.data

enum class OledTint(val label: String, val colorHex: Long) {
    WHITE("OLED White", 0xFFF1F5F9L),
    CYAN("Ice Cyan", 0xFF67E8F9L),
    BLUE("SH1106 Blue", 0xFF60A5FAL)
}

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
    val udpPort: Int = 4210,
    val udpRx: Long = 0L,
    val udpLost: Long = 0L,
    val udpBuf: Int = 0,
    val udpBufCap: Int = 24,
    val pomodoroActive: Boolean = false,
    val pomodoroSec: Long = 0,
    val imu: Boolean = false,
    val mode: String = "OFFLINE",
    val ip: String = "--",
    val rssi: Int = 0,
    val cpuMhz: Int = 80,
    val heap: Long = 0,
    val uptime: Long = 0,
    val fw: String = "--"
)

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
