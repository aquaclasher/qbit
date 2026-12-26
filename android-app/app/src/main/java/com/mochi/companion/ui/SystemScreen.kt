package com.mochi.companion.ui

import android.net.Uri
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.animation.AnimatedVisibility
import androidx.compose.foundation.BorderStroke
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.ExperimentalLayoutApi
import androidx.compose.foundation.layout.FlowRow
import androidx.compose.foundation.layout.PaddingValues
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.text.KeyboardOptions
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.rounded.ExpandLess
import androidx.compose.material.icons.rounded.ExpandMore
import androidx.compose.material.icons.rounded.Lock
import androidx.compose.material.icons.rounded.Visibility
import androidx.compose.material.icons.rounded.VisibilityOff
import androidx.compose.material.icons.rounded.Wifi
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.Button
import androidx.compose.material3.ButtonDefaults
import androidx.compose.material3.Card
import androidx.compose.material3.CardDefaults
import androidx.compose.material3.FilterChip
import androidx.compose.material3.Icon
import androidx.compose.material3.IconButton
import androidx.compose.material3.LinearProgressIndicator
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Slider
import androidx.compose.material3.Surface
import androidx.compose.material3.Switch
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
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
import androidx.compose.ui.text.input.KeyboardType
import androidx.compose.ui.text.input.PasswordVisualTransformation
import androidx.compose.ui.text.input.VisualTransformation
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import com.mochi.companion.BuildConfig
import com.mochi.companion.data.ScannedWifiNetwork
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
    val passKeyboard = remember { KeyboardOptions(keyboardType = KeyboardType.Password, autoCorrectEnabled = false) }
    val noAutoCorrect = remember { KeyboardOptions(autoCorrectEnabled = false) }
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
    var showManualWifi by remember { mutableStateOf(false) }
    var selectedScanNet by remember { mutableStateOf<ScannedWifiNetwork?>(null) }
    var dialogPass by remember { mutableStateOf("") }
    var dialogShowPass by remember { mutableStateOf(false) }
    var showBattCalDialog by remember { mutableStateOf(false) }
    var exactVoltInp by remember { mutableStateOf("") }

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
        verticalArrangement = Arrangement.spacedBy(10.dp)
    ) {
        // 1. Telemetry (clean summary + Stats for Nerds)
        item {
            MochiSectionCard(title = "Device Status") {
                Column(verticalArrangement = Arrangement.spacedBy(6.dp)) {
                    val transportLabel = when (vm.transportMode) {
                        TransportMode.LAN -> "LAN (${st.mode})"
                        TransportMode.CLOUD -> "Cloud TLS"
                        TransportMode.OFFLINE -> "Offline"
                    }
                    KvRow("Transport", transportLabel)
                    KvRow(
                        "Latency",
                        if (!vm.connected || vm.latencyMs <= 0) "--"
                        else "${vm.latencyMs} ms"
                    )
                    KvRow(
                        "Battery",
                        if (!vm.connected) "--"
                        else if (st.battPresent) "${st.battPct}% (${st.battState})"
                        else "Not Wired"
                    )
                    KvRow("Version", "FW v${st.fw} • App v${BuildConfig.VERSION_NAME}")

                    Row(
                        modifier = Modifier
                            .fillMaxWidth()
                            .padding(top = 4.dp),
                        horizontalArrangement = Arrangement.SpaceBetween,
                        verticalAlignment = Alignment.CenterVertically
                    ) {
                        Text("Stats for Nerds", fontSize = 12.sp, color = MochiCyan, fontWeight = FontWeight.Medium)
                        Switch(
                            checked = vm.statsForNerds,
                            onCheckedChange = { vm.toggleStatsForNerds(it) }
                        )
                    }

                    AnimatedVisibility(visible = vm.statsForNerds) {
                        Column(
                            modifier = Modifier.padding(top = 4.dp),
                            verticalArrangement = Arrangement.spacedBy(5.dp)
                        ) {
                            KvRow("IP / Host", "${st.ip} (${vm.host})")
                            KvRow("RSSI", if (st.mode == "AP") "SoftAP" else "${st.rssi} dBm")
                            KvRow(
                                "IMU",
                                if (!vm.connected) "--"
                                else if (st.imu) (if (st.deskActive) "Desk (0x68)" else "Travel (0x68)")
                                else "Not detected"
                            )
                            KvRow(
                                "Battery mV",
                                if (!vm.connected || !st.battPresent) "--"
                                else "${st.battMv} mV (${"%.3f".format(st.battCal)}x)"
                            )
                            KvRow("CPU / Heap", "${st.cpuMhz} MHz • ${st.heap / 1024} KB free")
                            KvRow(
                                "HTTP Loss (${vm.httpSampleCount})",
                                "${"%.1f".format(vm.httpLossPct)}% (${vm.httpFailedCount} missed)"
                            )
                            val udpTotal = st.udpRx + st.udpLost
                            val udpLossPct = if (udpTotal > 0L) (st.udpLost * 100f) / udpTotal.toFloat() else 0f
                            KvRow(
                                "UDP Loss",
                                if (!vm.connected) "--"
                                else if (udpTotal == 0L) "0.0%"
                                else "${"%.1f".format(udpLossPct)}% (${st.udpLost}/${udpTotal})"
                            )
                            KvRow(
                                "Video Buffer",
                                if (!vm.connected) "--" else "${st.udpBuf} / ${st.udpBufCap} frames"
                            )
                            KvRow(
                                "ESP32 Cloud",
                                if (!vm.connected) vm.cloudStateLabel
                                else if (st.cloudOk) "Connected"
                                else if (st.cloudEn) "Enabled (Offline)"
                                else "Off"
                            )
                            KvRow("Device ID", st.deviceId.ifBlank { vm.cloudConfig.deviceId.ifBlank { "--" } })
                            KvRow("Uptime", "${st.uptime}s")
                        }
                    }
                }
            }
        }

        // 2. Display, Touch & Reminders
        item {
            CollapsibleSectionCard(
                title = "Display, Touch & Reminders",
                badge = "H2O: ${if (st.waterMin == 0) "Off" else "${st.waterMin}m"}"
            ) {
                Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
                    Text("Brightness: ${brightness.roundToInt()}", fontSize = 12.sp)
                    Slider(
                        value = brightness,
                        onValueChange = { brightness = it },
                        valueRange = 10f..255f,
                        onValueChangeFinished = {
                            vm.updateSettings(mapOf("contrast" to brightness.roundToInt().toString()))
                        }
                    )

                    Text("Demo Speed: ${"%.1f".format(demoMs / 1000f)}s", fontSize = 12.sp)
                    Slider(
                        value = demoMs,
                        onValueChange = { demoMs = it },
                        valueRange = 1500f..15000f,
                        onValueChangeFinished = {
                            vm.updateSettings(mapOf("demoMs" to demoMs.roundToInt().toString()))
                        }
                    )

                    Text("Feed Me Interval", color = MochiMuted, fontSize = 11.sp)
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

                    Text("Water Reminder", color = MochiMuted, fontSize = 11.sp)
                    FlowRow(
                        horizontalArrangement = Arrangement.spacedBy(6.dp),
                        verticalArrangement = Arrangement.spacedBy(6.dp)
                    ) {
                        listOf(0 to "Off", 30 to "30m", 45 to "45m", 60 to "60m", 90 to "90m", 120 to "120m")
                            .forEach { (mins, lbl) ->
                                FilterChip(
                                    selected = st.waterMin == mins,
                                    onClick = { vm.updateSettings(mapOf("waterMin" to mins.toString())) },
                                    label = { Text(lbl, fontSize = 11.sp) }
                                )
                            }
                    }

                    Text("Single-Tap Action", color = MochiMuted, fontSize = 11.sp)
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

                    Text("IMU Mode", color = MochiMuted, fontSize = 11.sp)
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

                    Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                        Button(
                            onClick = { vm.calibrateImu() },
                            enabled = vm.connected,
                            modifier = Modifier.weight(1f)
                        ) { Text("Calibrate IMU", fontSize = 12.sp) }
                        OutlinedButton(
                            onClick = {
                                exactVoltInp = ""
                                showBattCalDialog = true
                            },
                            enabled = vm.connected && st.battPresent,
                            modifier = Modifier.weight(1f)
                        ) { Text("Calibrate Batt", fontSize = 12.sp) }
                    }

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
                    Row(
                        modifier = Modifier.fillMaxWidth(),
                        horizontalArrangement = Arrangement.SpaceBetween,
                        verticalAlignment = Alignment.CenterVertically
                    ) {
                        Text("App Launch Animation", fontSize = 13.sp)
                        Switch(
                            checked = vm.showSplash,
                            onCheckedChange = { vm.toggleShowSplash(it) }
                        )
                    }

                    Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                        OutlinedButton(
                            onClick = { vm.replayTutorial() },
                            enabled = vm.connected,
                            modifier = Modifier.weight(1f)
                        ) { Text("Replay Intro", fontSize = 12.sp) }
                        OutlinedButton(
                            onClick = { vm.armFirstBootIntro() },
                            enabled = vm.connected,
                            modifier = Modifier.weight(1f)
                        ) { Text("Reset First Boot", fontSize = 12.sp) }
                    }
                    Text(
                        "Reset First Boot plays the New User Experience on next power-on.",
                        color = MochiMuted,
                        fontSize = 11.sp
                    )
                    OutlinedButton(
                        onClick = { vm.replayAppOnboarding() },
                        modifier = Modifier.fillMaxWidth()
                    ) { Text("Replay App Setup Wizard", fontSize = 12.sp) }

                    if (vm.statsForNerds) {
                        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                            OutlinedButton(
                                onClick = { vm.doAction("water") },
                                enabled = vm.connected,
                                modifier = Modifier.weight(1f)
                            ) { Text("Test Water", fontSize = 11.sp) }
                            OutlinedButton(
                                onClick = { vm.doAction("battlow") },
                                enabled = vm.connected,
                                modifier = Modifier.weight(1f)
                            ) { Text("Test Low", fontSize = 11.sp) }
                            OutlinedButton(
                                onClick = { vm.doAction("battfull") },
                                enabled = vm.connected,
                                modifier = Modifier.weight(1f)
                            ) { Text("Test Full", fontSize = 11.sp) }
                        }
                    }
                }
            }
        }

        // 3. Any-Network Cloud Access (Private MQTT TLS)
        item {
            val cloudBadge = when {
                vm.cloudBrokerConnected && vm.cloudBotOnline -> "Online"
                vm.cloudConfig.enabled -> "ON"
                else -> "OFF"
            }
            CollapsibleSectionCard(
                title = "Cloud Access (MQTT TLS)",
                badge = cloudBadge
            ) {
                Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
                    Text(
                        text = vm.cloudStateLabel,
                        color = if (vm.cloudBrokerConnected && vm.cloudBotOnline) MochiGreen else MochiCyan,
                        fontSize = 12.sp,
                        fontWeight = FontWeight.Medium
                    )
                    Row(
                        modifier = Modifier.fillMaxWidth(),
                        horizontalArrangement = Arrangement.SpaceBetween,
                        verticalAlignment = Alignment.CenterVertically
                    ) {
                        Text("Enable Cloud", fontSize = 13.sp)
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
                        Text("Force Cloud Mode", fontSize = 12.sp)
                        Switch(
                            checked = cldForceInp,
                            onCheckedChange = { cldForceInp = it }
                        )
                    }
                    OutlinedTextField(
                        value = cldHostInp,
                        onValueChange = { cldHostInp = it },
                        label = { Text("Broker Host") },
                        singleLine = true,
                        keyboardOptions = noAutoCorrect,
                        modifier = Modifier.fillMaxWidth()
                    )
                    Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                        OutlinedTextField(
                            value = cldPortInp,
                            onValueChange = { cldPortInp = it.filter { ch -> ch.isDigit() }.take(5) },
                            label = { Text("Port") },
                            singleLine = true,
                            modifier = Modifier.weight(0.38f)
                        )
                        OutlinedTextField(
                            value = cldDevIdInp,
                            onValueChange = { cldDevIdInp = it },
                            label = { Text("Device ID") },
                            singleLine = true,
                            keyboardOptions = noAutoCorrect,
                            modifier = Modifier.weight(0.62f)
                        )
                    }
                    Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                        OutlinedTextField(
                            value = cldUserInp,
                            onValueChange = { cldUserInp = it },
                            label = { Text("Username") },
                            singleLine = true,
                            keyboardOptions = noAutoCorrect,
                            modifier = Modifier.weight(1f)
                        )
                        OutlinedTextField(
                            value = cldPassInp,
                            onValueChange = { cldPassInp = it },
                            label = { Text("Password") },
                            singleLine = true,
                            keyboardOptions = passKeyboard,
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
                        ) { Text("Phone Only", fontSize = 11.sp) }
                        Button(
                            onClick = { vm.syncCloudConfigToMochi(buildCloudCfg()) },
                            enabled = vm.transportMode == TransportMode.LAN,
                            modifier = Modifier.weight(1.3f)
                        ) { Text("Save & Sync to QBit", fontSize = 11.sp) }
                    }
                    Button(
                        onClick = { vm.resetCloudAccount() },
                        colors = ButtonDefaults.buttonColors(containerColor = MochiRed),
                        modifier = Modifier.fillMaxWidth()
                    ) { Text("Reset Cloud Account", fontSize = 12.sp) }
                    if (vm.statsForNerds) {
                        Text(
                            text = "Saves on phone & syncs enabled state to ESP32 over LAN. Disabling frees ~45 KB TLS RAM.",
                            color = MochiMuted,
                            fontSize = 11.sp
                        )
                    }
                }
            }
        }

        // 4. Updates & Wireless OTA
        item {
            CollapsibleSectionCard(
                title = "Updates & OTA",
                badge = "v${BuildConfig.VERSION_NAME}"
            ) {
                Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
                    OutlinedTextField(
                        value = repoInp,
                        onValueChange = { repoInp = it },
                        label = { Text("GitHub Repo (owner/repo)") },
                        singleLine = true,
                        modifier = Modifier.fillMaxWidth()
                    )
                    Row(
                        modifier = Modifier.fillMaxWidth(),
                        horizontalArrangement = Arrangement.SpaceBetween,
                        verticalAlignment = Alignment.CenterVertically
                    ) {
                        Text("Check on launch", fontSize = 13.sp)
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
                                vm.showToast("Saved repo")
                            },
                            modifier = Modifier.weight(1f)
                        ) { Text("Save", fontSize = 12.sp) }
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
                            ) { Text("Flash FW", fontSize = 11.sp, maxLines = 1) }
                        }
                    }

                    OutlinedButton(
                        onClick = { binPicker.launch(arrayOf("application/octet-stream", "*/*")) },
                        enabled = vm.transportMode == TransportMode.LAN && vm.updateProgress < 0f,
                        modifier = Modifier.fillMaxWidth()
                    ) { Text("Flash Local .bin (LAN OTA)", fontSize = 12.sp) }
                }
            }
        }

        // 5. Names
        item {
            CollapsibleSectionCard(
                title = "Companion & Owner Names",
                badge = st.botName
            ) {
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
                    ) { Text("Save Names") }
                }
            }
        }

        // 6. Multi-SSID Wi-Fi (IoT Scan & Tap-to-Connect)
        item {
            CollapsibleSectionCard(
                title = "Saved Wi-Fi Networks",
                badge = "${vm.savedWifiSsids.size}/5"
            ) {
                Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
                    if (vm.savedWifiSsids.isEmpty()) {
                        Text("No saved networks on QBit.", color = MochiMuted, fontSize = 12.sp)
                    } else {
                        val isAp = st.mode.equals("AP", ignoreCase = true)
                        vm.savedWifiSsids.forEachIndexed { idx, s ->
                            val isActive = !isAp && s == vm.activeWifiSsid && s.isNotEmpty()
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
                    }

                    Button(
                        onClick = { vm.scanNearbyWifi() },
                        enabled = vm.transportMode == TransportMode.LAN && !vm.isScanningWifi,
                        modifier = Modifier.fillMaxWidth()
                    ) {
                        Text(if (vm.isScanningWifi) "Scanning..." else "Scan Nearby Wi-Fi", fontSize = 12.sp)
                    }

                    if (vm.scannedWifiNetworks.isNotEmpty()) {
                        Column(verticalArrangement = Arrangement.spacedBy(6.dp)) {
                            vm.scannedWifiNetworks.forEach { net ->
                                val isSaved = vm.savedWifiSsids.contains(net.ssid)
                                val signalLabel = when {
                                    net.rssi >= -60 -> "Strong"
                                    net.rssi >= -72 -> "Good"
                                    net.rssi >= -82 -> "Fair"
                                    else -> "Weak"
                                }
                                Surface(
                                    shape = RoundedCornerShape(10.dp),
                                    color = MochiBg,
                                    border = BorderStroke(1.dp, if (isSaved) MochiCyan.copy(alpha = 0.5f) else MochiBorder),
                                    modifier = Modifier
                                        .fillMaxWidth()
                                        .clickable {
                                            selectedScanNet = net
                                            dialogPass = ""
                                            dialogShowPass = false
                                        }
                                ) {
                                    Row(
                                        modifier = Modifier
                                            .fillMaxWidth()
                                            .padding(horizontal = 12.dp, vertical = 10.dp),
                                        verticalAlignment = Alignment.CenterVertically,
                                        horizontalArrangement = Arrangement.spacedBy(8.dp)
                                    ) {
                                        Icon(
                                            imageVector = Icons.Rounded.Wifi,
                                            contentDescription = null,
                                            tint = if (isSaved) MochiCyan else MochiMuted
                                        )
                                        Column(modifier = Modifier.weight(1f)) {
                                            Text(
                                                text = if (isSaved) "${net.ssid}  •  Saved" else net.ssid,
                                                color = if (isSaved) MochiCyan else MochiText,
                                                fontSize = 13.sp,
                                                fontWeight = FontWeight.Medium
                                            )
                                            Text(
                                                text = if (vm.statsForNerds) "$signalLabel (${net.rssi} dBm)" else signalLabel,
                                                color = MochiMuted,
                                                fontSize = 11.sp
                                            )
                                        }
                                        if (net.open) {
                                            Text("Open", color = MochiGreen, fontSize = 11.sp)
                                        } else {
                                            Icon(
                                                imageVector = Icons.Rounded.Lock,
                                                contentDescription = "Secured",
                                                tint = MochiMuted
                                            )
                                        }
                                    }
                                }
                            }
                        }
                    }

                    TextButton(
                        onClick = { showManualWifi = !showManualWifi },
                        contentPadding = PaddingValues(horizontal = 4.dp, vertical = 2.dp)
                    ) {
                        Text(
                            if (showManualWifi) "Hide Manual Entry" else "Enter SSID Manually",
                            fontSize = 12.sp,
                            color = MochiCyan
                        )
                    }

                    AnimatedVisibility(visible = showManualWifi) {
                        Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
                            OutlinedTextField(
                                value = ssidInp,
                                onValueChange = { ssidInp = it },
                                label = { Text("Wi-Fi SSID") },
                                singleLine = true,
                                keyboardOptions = noAutoCorrect,
                                modifier = Modifier.fillMaxWidth()
                            )
                            OutlinedTextField(
                                value = passInp,
                                onValueChange = { passInp = it },
                                label = { Text("Wi-Fi Password") },
                                singleLine = true,
                                keyboardOptions = passKeyboard,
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
                                ) { Text("Add", fontSize = 11.sp) }
                                Button(
                                    onClick = {
                                        vm.addWifiNetwork(ssidInp, passInp, reboot = true)
                                        ssidInp = ""
                                        passInp = ""
                                    },
                                    enabled = vm.transportMode == TransportMode.LAN,
                                    modifier = Modifier.weight(1f)
                                ) { Text("Add & Reboot", fontSize = 11.sp) }
                            }
                        }
                    }

                    Button(
                        onClick = { vm.resetWifi() },
                        enabled = vm.transportMode == TransportMode.LAN,
                        colors = ButtonDefaults.buttonColors(containerColor = MochiRed),
                        modifier = Modifier.fillMaxWidth()
                    ) { Text("Reset Wi-Fi to AP", fontSize = 12.sp) }
                }
            }
        }
    }

    val picked = selectedScanNet
    if (picked != null) {
        AlertDialog(
            onDismissRequest = { selectedScanNet = null },
            containerColor = MochiCard,
            title = { Text("Connect to ${picked.ssid}", color = MochiText, fontSize = 16.sp) },
            text = {
                Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
                    if (picked.open) {
                        Text("Open network (no password needed).", color = MochiMuted, fontSize = 12.sp)
                    } else {
                        OutlinedTextField(
                            value = dialogPass,
                            onValueChange = { dialogPass = it },
                            label = { Text("Password") },
                            singleLine = true,
                            keyboardOptions = passKeyboard,
                            visualTransformation = if (dialogShowPass) VisualTransformation.None else PasswordVisualTransformation(),
                            trailingIcon = {
                                IconButton(onClick = { dialogShowPass = !dialogShowPass }) {
                                    Icon(
                                        imageVector = if (dialogShowPass) Icons.Rounded.VisibilityOff else Icons.Rounded.Visibility,
                                        contentDescription = "Toggle password visibility"
                                    )
                                }
                            },
                            modifier = Modifier.fillMaxWidth()
                        )
                    }
                    Text(
                        "QBit will save this network, reboot, and reconnect on your Wi-Fi.",
                        color = MochiMuted,
                        fontSize = 11.sp
                    )
                }
            },
            confirmButton = {
                Button(onClick = {
                    vm.addWifiNetwork(picked.ssid, if (picked.open) "" else dialogPass, reboot = true)
                    selectedScanNet = null
                }) { Text("Connect & Reboot", fontSize = 12.sp) }
            },
            dismissButton = {
                Row(horizontalArrangement = Arrangement.spacedBy(4.dp)) {
                    TextButton(onClick = { selectedScanNet = null }) {
                        Text("Cancel", fontSize = 12.sp)
                    }
                    TextButton(onClick = {
                        vm.addWifiNetwork(picked.ssid, if (picked.open) "" else dialogPass, reboot = false)
                        selectedScanNet = null
                    }) { Text("Save Only", fontSize = 12.sp) }
                }
            }
        )
    }

    if (showBattCalDialog) {
        val parsedV = exactVoltInp.trim().toFloatOrNull()
        val exactValid = parsedV != null && parsedV in 3.00f..4.35f
        AlertDialog(
            onDismissRequest = { showBattCalDialog = false },
            containerColor = MochiCard,
            title = { Text("Calibrate Battery", color = MochiText, fontSize = 16.sp) },
            text = {
                Column(verticalArrangement = Arrangement.spacedBy(10.dp)) {
                    Text(
                        "Reading: ${"%.2f".format(st.battMv / 1000f)}V (${st.battPct}%)  •  Scale: ${"%.3f".format(st.battCal)}x",
                        color = MochiCyan,
                        fontSize = 12.sp
                    )
                    Button(
                        onClick = {
                            vm.calibrateBatteryFull()
                            showBattCalDialog = false
                        },
                        modifier = Modifier.fillMaxWidth()
                    ) { Text("Set as Full (4.20V)", fontSize = 12.sp) }
                    Text(
                        "Tap right after the TP4056 LED turns blue (no multimeter needed).",
                        color = MochiMuted,
                        fontSize = 11.sp
                    )
                    OutlinedTextField(
                        value = exactVoltInp,
                        onValueChange = { exactVoltInp = it },
                        label = { Text("Or Exact Multimeter Voltage (V)") },
                        placeholder = { Text("e.g. 3.92") },
                        singleLine = true,
                        keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Decimal, autoCorrectEnabled = false),
                        modifier = Modifier.fillMaxWidth()
                    )
                    OutlinedButton(
                        onClick = {
                            if (exactValid && parsedV != null) {
                                vm.calibrateBatteryExactMv((parsedV * 1000f).roundToInt())
                                showBattCalDialog = false
                            }
                        },
                        enabled = exactValid,
                        modifier = Modifier.fillMaxWidth()
                    ) { Text("Apply Exact Voltage", fontSize = 12.sp) }
                }
            },
            confirmButton = {
                TextButton(onClick = { showBattCalDialog = false }) {
                    Text("Close", fontSize = 12.sp)
                }
            },
            dismissButton = {
                TextButton(onClick = {
                    vm.resetBatteryCalibration()
                    showBattCalDialog = false
                }) { Text("Reset 1.000x", color = MochiMuted, fontSize = 12.sp) }
            }
        )
    }
}

@Composable
private fun CollapsibleSectionCard(
    title: String,
    badge: String? = null,
    initiallyExpanded: Boolean = false,
    content: @Composable () -> Unit
) {
    var expanded by remember { mutableStateOf(initiallyExpanded) }
    Card(
        modifier = Modifier.fillMaxWidth(),
        shape = RoundedCornerShape(16.dp),
        colors = CardDefaults.cardColors(containerColor = MochiCard),
        border = BorderStroke(1.dp, MochiBorder)
    ) {
        Column(modifier = Modifier.fillMaxWidth()) {
            Row(
                modifier = Modifier
                    .fillMaxWidth()
                    .clickable { expanded = !expanded }
                    .padding(horizontal = 14.dp, vertical = 12.dp),
                verticalAlignment = Alignment.CenterVertically,
                horizontalArrangement = Arrangement.SpaceBetween
            ) {
                Text(
                    text = title.uppercase(),
                    color = MochiMuted,
                    fontSize = 11.sp,
                    fontWeight = FontWeight.SemiBold,
                    letterSpacing = 0.8.sp,
                    modifier = Modifier.weight(1f)
                )
                if (!badge.isNullOrBlank()) {
                    Text(
                        text = badge,
                        color = MochiCyan,
                        fontSize = 11.sp,
                        fontWeight = FontWeight.Medium,
                        modifier = Modifier.padding(end = 6.dp)
                    )
                }
                Icon(
                    imageVector = if (expanded) Icons.Rounded.ExpandLess else Icons.Rounded.ExpandMore,
                    contentDescription = if (expanded) "Collapse" else "Expand",
                    tint = MochiMuted
                )
            }
            AnimatedVisibility(visible = expanded) {
                Column(modifier = Modifier.padding(start = 14.dp, end = 14.dp, bottom = 14.dp)) {
                    Spacer(Modifier.height(2.dp))
                    content()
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
