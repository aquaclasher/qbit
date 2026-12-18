package com.mochi.companion.ui

import android.net.Uri
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.ExperimentalLayoutApi
import androidx.compose.foundation.layout.FlowRow
import androidx.compose.foundation.layout.PaddingValues
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.material3.Button
import androidx.compose.material3.ButtonDefaults
import androidx.compose.material3.FilterChip
import androidx.compose.material3.LinearProgressIndicator
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Slider
import androidx.compose.material3.Switch
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableFloatStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.input.PasswordVisualTransformation
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import com.mochi.companion.BuildConfig
import com.mochi.companion.data.TransportMode
import kotlin.math.roundToInt

@OptIn(ExperimentalLayoutApi::class)
@Composable
fun SystemScreen(vm: MochiViewModel) {
    val st = vm.status
    val binPicker = rememberLauncherForActivityResult(ActivityResultContracts.OpenDocument()) { uri: Uri? ->
        if (uri != null) vm.flashLocalFirmwareOta(uri)
    }

    var botNameInp by remember { mutableStateOf(st.botName) }
    var userNameInp by remember { mutableStateOf(st.userName) }
    var brightness by remember { mutableFloatStateOf(st.contrast.toFloat()) }
    var demoMs by remember { mutableFloatStateOf(st.demoMs.toFloat()) }
    var repoInp by remember { mutableStateOf(vm.githubRepo) }
    var cldEnabledInp by remember { mutableStateOf(vm.cloudConfig.enabled) }
    var cldHostInp by remember { mutableStateOf(vm.cloudConfig.host) }
    var cldPortInp by remember { mutableStateOf(vm.cloudConfig.port.toString()) }
    var cldUserInp by remember { mutableStateOf(vm.cloudConfig.username) }
    var cldPassInp by remember { mutableStateOf(vm.cloudConfig.password) }
    var cldDevIdInp by remember { mutableStateOf(vm.cloudConfig.deviceId.ifBlank { st.deviceId }) }
    var cldForceInp by remember { mutableStateOf(vm.cloudConfig.forceCloud) }
    var ssidInp by remember { mutableStateOf("") }
    var passInp by remember { mutableStateOf("") }

    LaunchedEffect(st.botName, st.userName, st.contrast, st.demoMs, st.deviceId) {
        if (vm.connected) {
            botNameInp = st.botName
            userNameInp = st.userName
            brightness = st.contrast.toFloat()
            demoMs = st.demoMs.toFloat()
            if (cldDevIdInp.isBlank() && st.deviceId.isNotBlank()) {
                cldDevIdInp = st.deviceId
            }
        }
    }

    LaunchedEffect(vm.cloudConfig) {
        cldEnabledInp = vm.cloudConfig.enabled
        if (vm.cloudConfig.host.isNotBlank()) cldHostInp = vm.cloudConfig.host
        cldPortInp = vm.cloudConfig.port.toString()
        if (vm.cloudConfig.username.isNotBlank()) cldUserInp = vm.cloudConfig.username
        if (vm.cloudConfig.password.isNotBlank()) cldPassInp = vm.cloudConfig.password
        if (vm.cloudConfig.deviceId.isNotBlank()) cldDevIdInp = vm.cloudConfig.deviceId
        cldForceInp = vm.cloudConfig.forceCloud
    }

    LazyColumn(
        modifier = Modifier.fillMaxSize(),
        contentPadding = PaddingValues(14.dp),
        verticalArrangement = Arrangement.spacedBy(12.dp)
    ) {
        // 1. Live Telemetry
        item {
            MochiSectionCard(title = "Live Device Telemetry") {
                Column(verticalArrangement = Arrangement.spacedBy(6.dp)) {
                    KvRow(
                        "Transport",
                        when (vm.transportMode) {
                            TransportMode.LAN -> "Local Wi-Fi (${st.mode})"
                            TransportMode.CLOUD -> "Cloud MQTT TLS"
                            TransportMode.OFFLINE -> "Offline"
                        }
                    )
                    KvRow("Status", if (vm.connected) "Online (${st.mode})" else "Offline")
                    KvRow(
                        "ESP32 Cloud",
                        if (!vm.connected) vm.cloudStateLabel
                        else if (st.cloudOk) "Connected (${st.deviceId})"
                        else if (st.cloudEn) "Enabled (Offline • ${st.deviceId})"
                        else "Off (${st.deviceId})"
                    )
                    KvRow("IP / Host", "${st.ip} (${vm.host})")
                    KvRow("Signal (RSSI)", if (st.mode == "AP") "SoftAP" else "${st.rssi} dBm")
                    KvRow(
                        "MPU-6050 IMU",
                        if (!vm.connected) "--"
                        else if (st.imu) (if (st.deskActive) "Desk (0x68)" else "Travel (0x68)")
                        else "Not detected"
                    )
                    KvRow(
                        "Battery (GPIO0)",
                        if (!vm.connected) "--"
                        else if (st.battPresent) "${st.battPct}% (${"%.2f".format(st.battMv / 1000f)}V) • ${st.battState}"
                        else "Not Wired"
                    )
                    KvRow("CPU / Heap", "${st.cpuMhz} MHz • ${st.heap / 1024} KB free")
                    KvRow(
                        "HTTP Loss (${vm.httpSampleCount})",
                        "${"%.1f".format(vm.httpLossPct)}% (${vm.httpFailedCount} missed)"
                    )
                    val udpTotal = st.udpRx + st.udpLost
                    val udpLossPct = if (udpTotal > 0L) (st.udpLost * 100f) / udpTotal.toFloat() else 0f
                    KvRow(
                        "UDP Stream Loss",
                        if (!vm.connected) "--"
                        else if (udpTotal == 0L) "0.0% (no stream)"
                        else "${"%.1f".format(udpLossPct)}% (${st.udpLost}/${udpTotal})"
                    )
                    KvRow(
                        "ESP32 Video Buffer",
                        if (!vm.connected) "--" else "${st.udpBuf} / ${st.udpBufCap} frames"
                    )
                    KvRow("Uptime / FW", "${st.uptime}s • ESP v${st.fw} • App v${BuildConfig.VERSION_NAME}")
                }
            }
        }

        // 2. GitHub Releases Auto-Updater & Dual OTA
        item {
            MochiSectionCard(title = "GitHub Auto-Updates & Wireless OTA") {
                Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
                    OutlinedTextField(
                        value = repoInp,
                        onValueChange = { repoInp = it },
                        label = { Text("Public GitHub Repo (owner/repo)") },
                        placeholder = { Text("e.g. aquaclasher/qbit") },
                        singleLine = true,
                        modifier = Modifier.fillMaxWidth()
                    )
                    Row(
                        modifier = Modifier.fillMaxWidth(),
                        horizontalArrangement = Arrangement.SpaceBetween,
                        verticalAlignment = Alignment.CenterVertically
                    ) {
                        Text("Check for updates on launch", fontSize = 13.sp)
                        Switch(
                            checked = vm.autoCheckUpdates,
                            onCheckedChange = { c ->
                                vm.updateGithubConfig(repoInp, c)
                            }
                        )
                    }
                    Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                        OutlinedButton(
                            onClick = {
                                vm.updateGithubConfig(repoInp, vm.autoCheckUpdates)
                                vm.showToast("Saved GitHub repo")
                            },
                            modifier = Modifier.weight(1f)
                        ) { Text("Save Repo", fontSize = 12.sp) }
                        Button(
                            onClick = {
                                vm.updateGithubConfig(repoInp, vm.autoCheckUpdates)
                                vm.checkForUpdates(silent = false)
                            },
                            enabled = !vm.isCheckingUpdate,
                            modifier = Modifier.weight(1f)
                        ) { Text(if (vm.isCheckingUpdate) "Checking..." else "Check Now", fontSize = 12.sp) }
                    }

                    Text(vm.updateStatusText, color = MochiCyan, fontSize = 12.sp)

                    if (vm.updateProgress >= 0f) {
                        LinearProgressIndicator(
                            progress = { vm.updateProgress.coerceIn(0f, 1f) },
                            modifier = Modifier.fillMaxWidth()
                        )
                    }

                    val rel = vm.releaseInfo
                    if (rel != null) {
                        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                            Button(
                                onClick = { vm.installRemoteApkUpdate() },
                                enabled = rel.apkUrl != null && vm.updateProgress < 0f,
                                modifier = Modifier.weight(1f)
                            ) { Text("Install APK (${rel.tagName})", fontSize = 11.sp, maxLines = 1) }

                            Button(
                                onClick = { vm.flashRemoteFirmwareOta() },
                                enabled = rel.fwBinUrl != null && vm.transportMode == TransportMode.LAN && vm.updateProgress < 0f,
                                modifier = Modifier.weight(1f)
                            ) { Text("Flash ESP32 FW", fontSize = 11.sp, maxLines = 1) }
                        }
                    }

                    OutlinedButton(
                        onClick = { binPicker.launch(arrayOf("application/octet-stream", "*/*")) },
                        enabled = vm.transportMode == TransportMode.LAN && vm.updateProgress < 0f,
                        modifier = Modifier.fillMaxWidth()
                    ) { Text("Flash Local .bin File (Wireless Web OTA)", fontSize = 12.sp) }
                }
            }
        }

        // 3. Identity & Boot Greeting
        item {
            MochiSectionCard(title = "Companion & Owner Names") {
                Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
                    Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                        OutlinedTextField(
                            value = botNameInp,
                            onValueChange = { if (it.length <= 14) botNameInp = it },
                            label = { Text("Bot Name") },
                            singleLine = true,
                            modifier = Modifier.weight(1f)
                        )
                        OutlinedTextField(
                            value = userNameInp,
                            onValueChange = { if (it.length <= 14) userNameInp = it },
                            label = { Text("Your Name") },
                            singleLine = true,
                            modifier = Modifier.weight(1f)
                        )
                    }
                    Button(
                        onClick = { vm.saveIdentity(botNameInp, userNameInp) },
                        enabled = vm.connected,
                        modifier = Modifier.fillMaxWidth()
                    ) { Text("Save Names & Greet Me") }
                }
            }
        }

        // 4. Display, Touch, Feed & IMU Settings
        item {
            MochiSectionCard(title = "Display, Touch & Personality") {
                Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
                    Text("OLED Brightness: ${brightness.roundToInt()}", fontSize = 12.sp)
                    Slider(
                        value = brightness,
                        onValueChange = { brightness = it },
                        valueRange = 10f..255f,
                        onValueChangeFinished = {
                            vm.updateSettings(mapOf("contrast" to brightness.roundToInt().toString()))
                        }
                    )

                    Text("Auto-Demo Speed: ${"%.1f".format(demoMs / 1000f)}s", fontSize = 12.sp)
                    Slider(
                        value = demoMs,
                        onValueChange = { demoMs = it },
                        valueRange = 1500f..15000f,
                        onValueChangeFinished = {
                            vm.updateSettings(mapOf("demoMs" to demoMs.roundToInt().toString()))
                        }
                    )

                    Text("Feed Me Frequency", color = MochiMuted, fontSize = 11.sp)
                    FlowRow(
                        horizontalArrangement = Arrangement.spacedBy(6.dp),
                        verticalArrangement = Arrangement.spacedBy(6.dp)
                    ) {
                        listOf(0 to "Off", 1 to "1m", 2 to "2m", 5 to "5m", 15 to "15m", 30 to "30m", 60 to "60m")
                            .forEach { (mins, lbl) ->
                                FilterChip(
                                    selected = st.hungryMin == mins,
                                    onClick = { vm.updateSettings(mapOf("hungryMin" to mins.toString())) },
                                    label = { Text(lbl, fontSize = 11.sp) }
                                )
                            }
                    }

                    Text("TTP223 Single-Tap Behavior", color = MochiMuted, fontSize = 11.sp)
                    Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                        listOf(0 to "Cycle", 1 to "Pet", 2 to "Boop").forEach { (m, lbl) ->
                            FilterChip(
                                selected = st.touchMode == m,
                                onClick = { vm.updateSettings(mapOf("touchMode" to m.toString())) },
                                label = { Text(lbl, fontSize = 11.sp) },
                                modifier = Modifier.weight(1f)
                            )
                        }
                    }

                    Text("IMU Sensitivity Mode", color = MochiMuted, fontSize = 11.sp)
                    Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                        listOf(0 to "Auto", 1 to "Desk", 2 to "Keychain").forEach { (m, lbl) ->
                            FilterChip(
                                selected = st.imuMode == m,
                                onClick = { vm.updateSettings(mapOf("imuMode" to m.toString())) },
                                label = { Text(lbl, fontSize = 11.sp) },
                                modifier = Modifier.weight(1f)
                            )
                        }
                    }

                    Button(
                        onClick = { vm.calibrateImu() },
                        enabled = vm.connected,
                        modifier = Modifier.fillMaxWidth()
                    ) { Text("Calibrate IMU (Keep Flat)") }

                    Row(
                        modifier = Modifier.fillMaxWidth(),
                        horizontalArrangement = Arrangement.SpaceBetween,
                        verticalAlignment = Alignment.CenterVertically
                    ) {
                        Text("Flip Display 180\u00B0", fontSize = 13.sp)
                        Switch(
                            checked = st.flip,
                            onCheckedChange = { c ->
                                vm.updateSettings(mapOf("flip" to if (c) "1" else "0"))
                            }
                        )
                    }
                    Row(
                        modifier = Modifier.fillMaxWidth(),
                        horizontalArrangement = Arrangement.SpaceBetween,
                        verticalAlignment = Alignment.CenterVertically
                    ) {
                        Text("Low Wi-Fi TX Power", fontSize = 13.sp)
                        Switch(
                            checked = st.wifiLowPwr,
                            onCheckedChange = { c ->
                                vm.updateSettings(mapOf("wifiLowPwr" to if (c) "1" else "0"))
                            }
                        )
                    }
                }
            }
        }

        // 5. Any-Network Cloud Access (HiveMQ Cloud MQTT over TLS)
        item {
            MochiSectionCard(title = "Any-Network Cloud Access (MQTT TLS)") {
                Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
                    Text(
                        text = "Status: ${vm.cloudStateLabel}",
                        color = if (vm.cloudBrokerConnected && vm.cloudBotOnline) MochiGreen else MochiCyan,
                        fontSize = 12.sp,
                        fontWeight = FontWeight.Medium
                    )
                    Text(
                        text = "Use a free HiveMQ Cloud Serverless cluster (port 8883) so your phone automatically fails over from home Wi-Fi to mobile data anywhere.",
                        color = MochiMuted,
                        fontSize = 11.sp
                    )
                    Row(
                        modifier = Modifier.fillMaxWidth(),
                        horizontalArrangement = Arrangement.SpaceBetween,
                        verticalAlignment = Alignment.CenterVertically
                    ) {
                        Text("Enable Cloud Access", fontSize = 13.sp)
                        Switch(
                            checked = cldEnabledInp,
                            onCheckedChange = { cldEnabledInp = it }
                        )
                    }
                    Row(
                        modifier = Modifier.fillMaxWidth(),
                        horizontalArrangement = Arrangement.SpaceBetween,
                        verticalAlignment = Alignment.CenterVertically
                    ) {
                        Text("Force Cloud Mode (Test on Home Wi-Fi)", fontSize = 12.sp)
                        Switch(
                            checked = cldForceInp,
                            onCheckedChange = { cldForceInp = it }
                        )
                    }
                    OutlinedTextField(
                        value = cldHostInp,
                        onValueChange = { cldHostInp = it },
                        label = { Text("Broker Host (e.g. xxx.s1.eu.hivemq.cloud)") },
                        singleLine = true,
                        modifier = Modifier.fillMaxWidth()
                    )
                    Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                        OutlinedTextField(
                            value = cldPortInp,
                            onValueChange = { cldPortInp = it.filter { ch -> ch.isDigit() }.take(5) },
                            label = { Text("TLS Port") },
                            singleLine = true,
                            modifier = Modifier.weight(0.38f)
                        )
                        OutlinedTextField(
                            value = cldDevIdInp,
                            onValueChange = { cldDevIdInp = it },
                            label = { Text("Device ID") },
                            singleLine = true,
                            modifier = Modifier.weight(0.62f)
                        )
                    }
                    Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                        OutlinedTextField(
                            value = cldUserInp,
                            onValueChange = { cldUserInp = it },
                            label = { Text("MQTT Username") },
                            singleLine = true,
                            modifier = Modifier.weight(1f)
                        )
                        OutlinedTextField(
                            value = cldPassInp,
                            onValueChange = { cldPassInp = it },
                            label = { Text("MQTT Password") },
                            singleLine = true,
                            visualTransformation = PasswordVisualTransformation(),
                            modifier = Modifier.weight(1f)
                        )
                    }
                    val buildCloudCfg = {
                        vm.cloudConfig.copy(
                            enabled = cldEnabledInp,
                            host = cldHostInp.trim(),
                            port = cldPortInp.toIntOrNull()?.coerceIn(1, 65535) ?: 8883,
                            username = cldUserInp.trim(),
                            password = cldPassInp,
                            deviceId = cldDevIdInp.trim(),
                            forceCloud = cldForceInp
                        )
                    }
                    Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                        OutlinedButton(
                            onClick = { vm.saveCloudConfigOnPhone(buildCloudCfg()) },
                            modifier = Modifier.weight(1f)
                        ) { Text("Save on Phone", fontSize = 11.sp) }
                        Button(
                            onClick = { vm.syncCloudConfigToMochi(buildCloudCfg()) },
                            enabled = vm.transportMode == TransportMode.LAN,
                            modifier = Modifier.weight(1f)
                        ) { Text("Sync to Mochi (LAN)", fontSize = 11.sp) }
                    }
                }
            }
        }

        // 6. Multi-SSID Wi-Fi Provisioning (Up to 5 saved networks)
        item {
            MochiSectionCard(title = "Saved Wi-Fi Networks (${vm.savedWifiSsids.size}/5)") {
                Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
                    if (vm.savedWifiSsids.isNotEmpty()) {
                        vm.savedWifiSsids.forEachIndexed { idx, s ->
                            val isActive = s == vm.activeWifiSsid && s.isNotEmpty()
                            Row(
                                modifier = Modifier.fillMaxWidth(),
                                horizontalArrangement = Arrangement.SpaceBetween,
                                verticalAlignment = Alignment.CenterVertically
                            ) {
                                Text(
                                    text = if (isActive) "$s (Connected)" else s,
                                    color = if (isActive) MochiCyan else MochiText,
                                    fontSize = 13.sp,
                                    modifier = Modifier.weight(1f)
                                )
                                OutlinedButton(
                                    onClick = { vm.deleteWifiNetwork(idx) },
                                    enabled = vm.transportMode == TransportMode.LAN,
                                    contentPadding = PaddingValues(horizontal = 10.dp, vertical = 4.dp)
                                ) { Text("Remove", fontSize = 11.sp) }
                            }
                        }
                    } else {
                        Text(
                            "Add up to 5 Wi-Fi networks (Home, Hostel, Mobile Hotspot). Mochi connects to the strongest one automatically.",
                            color = MochiMuted,
                            fontSize = 11.sp
                        )
                    }

                    OutlinedTextField(
                        value = ssidInp,
                        onValueChange = { ssidInp = it },
                        label = { Text("Wi-Fi SSID") },
                        singleLine = true,
                        modifier = Modifier.fillMaxWidth()
                    )
                    OutlinedTextField(
                        value = passInp,
                        onValueChange = { passInp = it },
                        label = { Text("Wi-Fi Password") },
                        singleLine = true,
                        visualTransformation = PasswordVisualTransformation(),
                        modifier = Modifier.fillMaxWidth()
                    )
                    Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                        OutlinedButton(
                            onClick = {
                                vm.addWifiNetwork(ssidInp, passInp, reboot = false)
                                ssidInp = ""
                                passInp = ""
                            },
                            enabled = vm.transportMode == TransportMode.LAN,
                            modifier = Modifier.weight(1f)
                        ) { Text("Add Network", fontSize = 11.sp) }
                        Button(
                            onClick = { vm.addWifiNetwork(ssidInp, passInp, reboot = true) },
                            enabled = vm.transportMode == TransportMode.LAN,
                            modifier = Modifier.weight(1f)
                        ) { Text("Add & Reboot", fontSize = 11.sp) }
                    }
                    Button(
                        onClick = { vm.resetWifi() },
                        enabled = vm.transportMode == TransportMode.LAN,
                        colors = ButtonDefaults.buttonColors(containerColor = MochiRed),
                        modifier = Modifier.fillMaxWidth()
                    ) { Text("Clear All & Reset to AP", fontSize = 12.sp) }
                }
            }
        }
    }
}

@Composable
private fun KvRow(label: String, value: String) {
    Row(
        modifier = Modifier.fillMaxWidth(),
        horizontalArrangement = Arrangement.SpaceBetween
    ) {
        Text(label, color = MochiMuted, fontSize = 12.sp)
        Text(value, color = MochiText, fontWeight = FontWeight.Medium, fontSize = 12.sp)
    }
}
