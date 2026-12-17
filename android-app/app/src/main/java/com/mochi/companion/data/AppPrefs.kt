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

    var oledTint: OledTint
        get() {
            val ord = prefs.getInt("oled_tint", OledTint.CYAN.ordinal)
            return OledTint.entries.getOrElse(ord) { OledTint.CYAN }
        }
        set(value) {
            prefs.edit().putInt("oled_tint", value.ordinal).apply()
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
