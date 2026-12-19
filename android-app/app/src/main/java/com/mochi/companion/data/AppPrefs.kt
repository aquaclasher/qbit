package com.mochi.companion.data

import android.content.Context

class AppPrefs(context: Context) {
    private val prefs = context.getSharedPreferences("mochi_companion_prefs", Context.MODE_PRIVATE)

    var host: String
        get() = prefs.getString("host", "mochi.local") ?: "mochi.local"
        set(value) {
            val cleaned = value.trim().ifEmpty { "mochi.local" }
            prefs.edit().putString("host", cleaned).apply()
            addSavedHost(cleaned)
        }

    var githubRepo: String
        get() = prefs.getString("github_repo", DEFAULT_GITHUB_REPO)
            ?.trim()?.ifEmpty { DEFAULT_GITHUB_REPO } ?: DEFAULT_GITHUB_REPO
        set(value) {
            val cleaned = value.trim().ifEmpty { DEFAULT_GITHUB_REPO }
            prefs.edit().putString("github_repo", cleaned).apply()
        }

    companion object {
        const val DEFAULT_GITHUB_REPO = "aquaclasher/qbit"
    }

    var autoCheckUpdates: Boolean
        get() = prefs.getBoolean("auto_check_updates", true)
        set(value) {
            prefs.edit().putBoolean("auto_check_updates", value).apply()
        }

    var statsForNerds: Boolean
        get() = prefs.getBoolean("stats_for_nerds", false)
        set(value) {
            prefs.edit().putBoolean("stats_for_nerds", value).apply()
        }

    var showSplash: Boolean
        get() = prefs.getBoolean("show_splash", true)
        set(value) {
            prefs.edit().putBoolean("show_splash", value).apply()
        }

    var showOledPreview: Boolean
        get() = prefs.getBoolean("show_oled_preview", false)
        set(value) {
            prefs.edit().putBoolean("show_oled_preview", value).apply()
        }

    var karaokeSnifferEnabled: Boolean
        get() = prefs.getBoolean("karaoke_sniffer_enabled", false)
        set(value) {
            prefs.edit().putBoolean("karaoke_sniffer_enabled", value).apply()
        }

    var oledTint: OledTint
        get() {
            val ord = prefs.getInt("oled_tint", OledTint.CYAN.ordinal)
            return OledTint.entries.getOrElse(ord) { OledTint.CYAN }
        }
        set(value) {
            prefs.edit().putInt("oled_tint", value.ordinal).apply()
        }

    var vaultTreeUri: String
        get() = prefs.getString("vault_tree_uri", "") ?: ""
        set(value) {
            prefs.edit().putString("vault_tree_uri", value.trim()).apply()
        }

    var vaultFolderLabel: String
        get() = prefs.getString("vault_folder_label", "Private App Storage") ?: "Private App Storage"
        set(value) {
            prefs.edit().putString("vault_folder_label", value.ifBlank { "Private App Storage" }).apply()
        }

    var cloudConfig: CloudConfig
        get() = CloudConfig(
            enabled = prefs.getBoolean("cloud_enabled", false),
            host = prefs.getString("cloud_host", "") ?: "",
            port = prefs.getInt("cloud_port", 8883).coerceIn(1, 65535),
            username = prefs.getString("cloud_user", "") ?: "",
            password = prefs.getString("cloud_pass", "") ?: "",
            deviceId = prefs.getString("cloud_device_id", "") ?: "",
            forceCloud = prefs.getBoolean("cloud_force", false)
        )
        set(value) {
            prefs.edit()
                .putBoolean("cloud_enabled", value.enabled)
                .putString("cloud_host", value.host.trim())
                .putInt("cloud_port", value.port.coerceIn(1, 65535))
                .putString("cloud_user", value.username.trim())
                .putString("cloud_pass", value.password)
                .putString("cloud_device_id", value.deviceId.trim())
                .putBoolean("cloud_force", value.forceCloud)
                .apply()
        }

    fun getSavedHosts(): List<String> {
        val raw = prefs.getString("saved_hosts", "mochi.local,192.168.4.1") ?: "mochi.local,192.168.4.1"
        return raw.split(',').map { it.trim() }.filter { it.isNotEmpty() }.distinct()
    }

    fun addSavedHost(newHost: String) {
        val clean = newHost.trim()
        if (clean.isEmpty()) return
        val list = getSavedHosts().toMutableList()
        list.remove(clean)
        list.add(0, clean)
        prefs.edit().putString("saved_hosts", list.take(8).joinToString(",")).apply()
    }
}
