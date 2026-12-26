package com.mochi.companion.ui

import android.content.Intent
import android.provider.Settings
import androidx.compose.animation.AnimatedVisibility
import androidx.compose.foundation.BorderStroke
import androidx.compose.foundation.background
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.text.KeyboardOptions
import androidx.compose.foundation.verticalScroll
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.rounded.CheckCircle
import androidx.compose.material.icons.rounded.Cloud
import androidx.compose.material.icons.rounded.Lock
import androidx.compose.material.icons.rounded.TouchApp
import androidx.compose.material.icons.rounded.Visibility
import androidx.compose.material.icons.rounded.VisibilityOff
import androidx.compose.material.icons.rounded.Wifi
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.Button
import androidx.compose.material3.Card
import androidx.compose.material3.CardDefaults
import androidx.compose.material3.Icon
import androidx.compose.material3.IconButton
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Surface
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.input.KeyboardType
import androidx.compose.ui.text.input.PasswordVisualTransformation
import androidx.compose.ui.text.input.VisualTransformation
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import com.mochi.companion.data.ScannedWifiNetwork
import com.mochi.companion.data.TransportMode

/**
 * Fresh-start 4-step guided onboarding wizard:
 *  0: Link QBit (MochiBot-Setup AP or LAN mDNS)
 *  1: Connect Home Wi-Fi (scan nearby -> tap -> password -> captures claim token)
 *  2: Create QBit Cloud Account (POST :8443/claim, or skip for local-only)
 *  3: Personalize names + quick gesture cheat sheet
 */
@Composable
fun OnboardingWizardOverlay(vm: MochiViewModel) {
    val ctx = LocalContext.current
    val isLan = vm.transportMode == TransportMode.LAN
    val passKeyboard = remember { KeyboardOptions(keyboardType = KeyboardType.Password, autoCorrectEnabled = false) }
    val noAutoCorrect = remember { KeyboardOptions(autoCorrectEnabled = false) }
    var step by remember { mutableIntStateOf(0) }

    var pickedNet by remember { mutableStateOf<ScannedWifiNetwork?>(null) }
    var wifiPass by remember { mutableStateOf("") }
    var wifiShowPass by remember { mutableStateOf(false) }
    var showManualWifi by remember { mutableStateOf(false) }
    var manualSsid by remember { mutableStateOf("") }

    var cloudUser by remember { mutableStateOf("") }
    var cloudPass by remember { mutableStateOf("") }
    var cloudShowPass by remember { mutableStateOf(false) }

    var botName by remember { mutableStateOf(vm.status.botName.ifBlank { "QBit" }) }
    var userName by remember { mutableStateOf(vm.status.userName) }

    LaunchedEffect(Unit) {
        vm.probeQbitForOnboarding()
    }

    LaunchedEffect(step, isLan) {
        if (step == 1 && isLan && vm.scannedWifiNetworks.isEmpty() && !vm.isScanningWifi) {
            vm.scanNearbyWifi()
        }
    }

    val openWifiSettings = {
        runCatching { ctx.startActivity(Intent(Settings.ACTION_WIFI_SETTINGS)) }
    }

    Box(
        modifier = Modifier
            .fillMaxSize()
            .background(MochiBg)
            .padding(horizontal = 20.dp, vertical = 18.dp)
    ) {
        Column(modifier = Modifier.fillMaxSize()) {
            // Header with progress dots + Skip
            Row(
                modifier = Modifier.fillMaxWidth(),
                verticalAlignment = Alignment.CenterVertically,
                horizontalArrangement = Arrangement.SpaceBetween
            ) {
                Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                    repeat(4) { idx ->
                        val active = idx == step
                        val done = idx < step
                        Box(
                            modifier = Modifier
                                .size(width = if (active) 24.dp else 8.dp, height = 8.dp)
                                .clip(CircleShape)
                                .background(
                                    when {
                                        active -> MochiCyan
                                        done -> MochiGreen
                                        else -> MochiBorder
                                    }
                                )
                        )
                    }
                }
                TextButton(onClick = { vm.completeOnboarding() }) {
                    Text("Skip", color = MochiMuted, fontSize = 13.sp)
                }
            }

            Spacer(Modifier.height(10.dp))

            Column(
                modifier = Modifier
                    .weight(1f)
                    .verticalScroll(rememberScrollState()),
                verticalArrangement = Arrangement.spacedBy(12.dp)
            ) {
                when (step) {
                    // STEP 0: LINK QBIT
                    0 -> {
                        Text("Welcome to QBit", color = MochiText, fontSize = 24.sp, fontWeight = FontWeight.Bold)
                        Text(
                            "Scan the QR code on QBit's screen to join MochiBot-Setup Wi-Fi, or tap below to connect manually.",
                            color = MochiMuted,
                            fontSize = 13.sp
                        )
                        Card(
                            shape = RoundedCornerShape(16.dp),
                            colors = CardDefaults.cardColors(containerColor = MochiCard),
                            border = BorderStroke(1.dp, if (isLan) MochiGreen else MochiBorder),
                            modifier = Modifier.fillMaxWidth()
                        ) {
                            Row(
                                modifier = Modifier.padding(16.dp),
                                verticalAlignment = Alignment.CenterVertically,
                                horizontalArrangement = Arrangement.spacedBy(12.dp)
                            ) {
                                Icon(
                                    imageVector = if (isLan) Icons.Rounded.CheckCircle else Icons.Rounded.Wifi,
                                    contentDescription = null,
                                    tint = if (isLan) MochiGreen else MochiCyan,
                                    modifier = Modifier.size(30.dp)
                                )
                                Column(modifier = Modifier.weight(1f)) {
                                    Text(
                                        text = when {
                                            isLan -> "Connected to ${vm.status.botName} (${vm.status.mode})"
                                            vm.isProbingOnboarding -> "Searching for QBit..."
                                            else -> "Not connected yet"
                                        },
                                        color = MochiText,
                                        fontWeight = FontWeight.SemiBold,
                                        fontSize = 14.sp
                                    )
                                    Text(
                                        text = if (isLan) "Host: ${vm.host}" else "AP: MochiBot-Setup  •  Pass: mochibot",
                                        color = MochiMuted,
                                        fontSize = 12.sp
                                    )
                                }
                            }
                        }

                        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                            OutlinedButton(
                                onClick = { openWifiSettings() },
                                modifier = Modifier.weight(1f)
                            ) { Text("Open Wi-Fi", fontSize = 12.sp) }
                            OutlinedButton(
                                onClick = { vm.probeQbitForOnboarding() },
                                enabled = !vm.isProbingOnboarding,
                                modifier = Modifier.weight(1f)
                            ) { Text(if (vm.isProbingOnboarding) "Checking..." else "Check Now", fontSize = 12.sp) }
                        }

                        Button(
                            onClick = { step = 1 },
                            enabled = isLan,
                            modifier = Modifier.fillMaxWidth()
                        ) { Text("Continue to Home Wi-Fi") }

                        TextButton(
                            onClick = { step = 3 },
                            modifier = Modifier.align(Alignment.CenterHorizontally)
                        ) { Text("Skip Wi-Fi Setup for Now", color = MochiMuted, fontSize = 12.sp) }
                    }

                    // STEP 1: CONNECT HOME WI-FI
                    1 -> {
                        Text("Connect Home Wi-Fi", color = MochiText, fontSize = 24.sp, fontWeight = FontWeight.Bold)
                        Text(
                            "Pick your 2.4 GHz home Wi-Fi so QBit can sync weather, updates, and cloud access.",
                            color = MochiMuted,
                            fontSize = 13.sp
                        )

                        Button(
                            onClick = { vm.scanNearbyWifi() },
                            enabled = isLan && !vm.isScanningWifi,
                            modifier = Modifier.fillMaxWidth()
                        ) {
                            Text(if (vm.isScanningWifi) "Scanning Nearby Networks..." else "Scan Nearby Wi-Fi")
                        }

                        vm.scannedWifiNetworks.forEach { net ->
                            val selected = pickedNet?.ssid == net.ssid
                            Surface(
                                shape = RoundedCornerShape(12.dp),
                                color = if (selected) MochiCyan.copy(alpha = 0.14f) else MochiCard,
                                border = BorderStroke(1.dp, if (selected) MochiCyan else MochiBorder),
                                modifier = Modifier
                                    .fillMaxWidth()
                                    .clickable {
                                        pickedNet = net
                                        wifiPass = ""
                                        wifiShowPass = false
                                    }
                            ) {
                                Row(
                                    modifier = Modifier.padding(horizontal = 14.dp, vertical = 12.dp),
                                    verticalAlignment = Alignment.CenterVertically,
                                    horizontalArrangement = Arrangement.spacedBy(10.dp)
                                ) {
                                    Icon(Icons.Rounded.Wifi, contentDescription = null, tint = if (selected) MochiCyan else MochiMuted)
                                    Text(net.ssid, color = MochiText, fontSize = 14.sp, modifier = Modifier.weight(1f))
                                    if (net.open) Text("Open", color = MochiGreen, fontSize = 11.sp)
                                    else Icon(Icons.Rounded.Lock, contentDescription = "Secured", tint = MochiMuted, modifier = Modifier.size(16.dp))
                                }
                            }
                        }

                        AnimatedVisibility(visible = showManualWifi) {
                            Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
                                OutlinedTextField(
                                    value = manualSsid,
                                    onValueChange = { manualSsid = it },
                                    label = { Text("Wi-Fi SSID") },
                                    singleLine = true,
                                    keyboardOptions = noAutoCorrect,
                                    modifier = Modifier.fillMaxWidth()
                                )
                                OutlinedTextField(
                                    value = wifiPass,
                                    onValueChange = { wifiPass = it },
                                    label = { Text("Password") },
                                    singleLine = true,
                                    keyboardOptions = passKeyboard,
                                    visualTransformation = if (wifiShowPass) VisualTransformation.None else PasswordVisualTransformation(),
                                    trailingIcon = {
                                        IconButton(onClick = { wifiShowPass = !wifiShowPass }) {
                                            Icon(
                                                if (wifiShowPass) Icons.Rounded.VisibilityOff else Icons.Rounded.Visibility,
                                                contentDescription = "Toggle password"
                                            )
                                        }
                                    },
                                    modifier = Modifier.fillMaxWidth()
                                )
                                Button(
                                    onClick = {
                                        val ssid = manualSsid.trim()
                                        if (ssid.isNotEmpty()) {
                                            vm.addWifiNetwork(ssid, wifiPass, reboot = true)
                                            manualSsid = ""
                                            wifiPass = ""
                                            step = 2
                                        }
                                    },
                                    modifier = Modifier.fillMaxWidth()
                                ) { Text("Connect QBit & Continue") }
                            }
                        }

                        Row(
                            modifier = Modifier.fillMaxWidth(),
                            horizontalArrangement = Arrangement.SpaceBetween
                        ) {
                            TextButton(onClick = {
                                pickedNet = null
                                showManualWifi = !showManualWifi
                            }) {
                                Text(if (showManualWifi) "Hide Manual" else "Enter Manually", color = MochiCyan, fontSize = 12.sp)
                            }
                            TextButton(onClick = { step = 2 }) {
                                Text(
                                    if (vm.status.mode.equals("STA", ignoreCase = true)) "Already Connected →" else "Skip →",
                                    color = MochiMuted,
                                    fontSize = 12.sp
                                )
                            }
                        }
                    }

                    // STEP 2: CREATE CLOUD ACCOUNT
                    2 -> {
                        Text("Create QBit Account", color = MochiText, fontSize = 24.sp, fontWeight = FontWeight.Bold)
                        Text(
                            "Switch your phone back to home Wi-Fi or mobile data so you can reach your QBit anywhere.",
                            color = MochiMuted,
                            fontSize = 13.sp
                        )

                        Card(
                            shape = RoundedCornerShape(14.dp),
                            colors = CardDefaults.cardColors(containerColor = MochiCard),
                            border = BorderStroke(1.dp, MochiBorder),
                            modifier = Modifier.fillMaxWidth()
                        ) {
                            Row(
                                modifier = Modifier.padding(14.dp),
                                verticalAlignment = Alignment.CenterVertically,
                                horizontalArrangement = Arrangement.spacedBy(10.dp)
                            ) {
                                Icon(Icons.Rounded.Cloud, contentDescription = null, tint = MochiViolet)
                                Column(modifier = Modifier.weight(1f)) {
                                    Text(
                                        "Device: ${vm.pendingClaimDeviceId.ifBlank { vm.status.deviceId.ifBlank { "Waiting..." } }}",
                                        color = MochiText,
                                        fontSize = 13.sp,
                                        fontWeight = FontWeight.Medium
                                    )
                                    Text(
                                        if (vm.pendingClaimCode.isNotBlank()) "Claim token captured ✓"
                                        else "Connect to MochiBot-Setup AP first to capture token",
                                        color = if (vm.pendingClaimCode.isNotBlank()) MochiGreen else MochiMuted,
                                        fontSize = 11.sp
                                    )
                                }
                            }
                        }

                        OutlinedButton(
                            onClick = { openWifiSettings() },
                            modifier = Modifier.fillMaxWidth()
                        ) { Text("Switch Phone Back to Home Wi-Fi") }

                        OutlinedTextField(
                            value = cloudUser,
                            onValueChange = {
                                cloudUser = it
                                vm.clearClaimError()
                            },
                            label = { Text("Choose Username") },
                            supportingText = { Text("3-32 letters, numbers, _ or -", fontSize = 11.sp) },
                            singleLine = true,
                            keyboardOptions = noAutoCorrect,
                            modifier = Modifier.fillMaxWidth()
                        )
                        OutlinedTextField(
                            value = cloudPass,
                            onValueChange = {
                                cloudPass = it
                                vm.clearClaimError()
                            },
                            label = { Text("Choose Password") },
                            supportingText = { Text("6+ characters (no colons)", fontSize = 11.sp) },
                            singleLine = true,
                            keyboardOptions = passKeyboard,
                            visualTransformation = if (cloudShowPass) VisualTransformation.None else PasswordVisualTransformation(),
                            trailingIcon = {
                                IconButton(onClick = { cloudShowPass = !cloudShowPass }) {
                                    Icon(
                                        if (cloudShowPass) Icons.Rounded.VisibilityOff else Icons.Rounded.Visibility,
                                        contentDescription = "Toggle password"
                                    )
                                }
                            },
                            modifier = Modifier.fillMaxWidth()
                        )

                        vm.claimErrorMessage?.let { err ->
                            Text(err, color = MochiRed, fontSize = 12.sp)
                        }

                        Button(
                            onClick = {
                                vm.claimCloudAccount(cloudUser, cloudPass) {
                                    step = 3
                                }
                            },
                            enabled = !vm.isClaimingCloud && vm.pendingClaimCode.isNotBlank(),
                            modifier = Modifier.fillMaxWidth()
                        ) { Text(if (vm.isClaimingCloud) "Creating Account..." else "Create Account & Link") }

                        TextButton(
                            onClick = { step = 3 },
                            modifier = Modifier.align(Alignment.CenterHorizontally)
                        ) { Text("Skip (Use Local Wi-Fi Only)", color = MochiMuted, fontSize = 12.sp) }
                    }

                    // STEP 3: PERSONALIZE & QUICK TOUR
                    3 -> {
                        Text("You're All Set!", color = MochiText, fontSize = 24.sp, fontWeight = FontWeight.Bold)
                        Text(
                            "Name your companion and keep these quick touch gestures handy.",
                            color = MochiMuted,
                            fontSize = 13.sp
                        )

                        OutlinedTextField(
                            value = botName,
                            onValueChange = { if (it.length <= 14) botName = it },
                            label = { Text("Bot Name") },
                            singleLine = true,
                            modifier = Modifier.fillMaxWidth()
                        )
                        OutlinedTextField(
                            value = userName,
                            onValueChange = { if (it.length <= 14) userName = it },
                            label = { Text("Your Name") },
                            singleLine = true,
                            modifier = Modifier.fillMaxWidth()
                        )

                        Card(
                            shape = RoundedCornerShape(14.dp),
                            colors = CardDefaults.cardColors(containerColor = MochiCard),
                            border = BorderStroke(1.dp, MochiBorder),
                            modifier = Modifier.fillMaxWidth()
                        ) {
                            Column(
                                modifier = Modifier.padding(14.dp),
                                verticalArrangement = Arrangement.spacedBy(6.dp)
                            ) {
                                Row(
                                    verticalAlignment = Alignment.CenterVertically,
                                    horizontalArrangement = Arrangement.spacedBy(8.dp)
                                ) {
                                    Icon(Icons.Rounded.TouchApp, contentDescription = null, tint = MochiCyan, modifier = Modifier.size(18.dp))
                                    Text("Quick Top-Pad Gestures", color = MochiText, fontWeight = FontWeight.SemiBold, fontSize = 13.sp)
                                }
                                Text("• Hold Top  →  Pet QBit (or wake from sleep)", color = MochiMuted, fontSize = 12.sp)
                                Text("• 2× Tap    →  Next mood", color = MochiMuted, fontSize = 12.sp)
                                Text("• 3× Tap    →  Wi-Fi ON / OFF", color = MochiMuted, fontSize = 12.sp)
                                Text("• 4× Tap    →  Mini-Games menu", color = MochiMuted, fontSize = 12.sp)
                                Text("• Tap+Hold  →  OLED Menu", color = MochiMuted, fontSize = 12.sp)
                            }
                        }

                        Button(
                            onClick = {
                                if (vm.connected && botName.isNotBlank()) {
                                    vm.saveIdentity(botName, userName)
                                }
                                vm.completeOnboarding()
                            },
                            modifier = Modifier.fillMaxWidth()
                        ) { Text("Meet ${botName.ifBlank { "QBit" }}!") }
                    }
                }
            }
        }
    }

    val dialogNet = pickedNet
    if (dialogNet != null) {
        AlertDialog(
            onDismissRequest = { pickedNet = null },
            containerColor = MochiCard,
            title = { Text("Connect to ${dialogNet.ssid}", color = MochiText, fontSize = 16.sp) },
            text = {
                Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
                    if (dialogNet.open) {
                        Text("Open network (no password needed).", color = MochiMuted, fontSize = 12.sp)
                    } else {
                        OutlinedTextField(
                            value = wifiPass,
                            onValueChange = { wifiPass = it },
                            label = { Text("Password") },
                            singleLine = true,
                            keyboardOptions = passKeyboard,
                            visualTransformation = if (wifiShowPass) VisualTransformation.None else PasswordVisualTransformation(),
                            trailingIcon = {
                                IconButton(onClick = { wifiShowPass = !wifiShowPass }) {
                                    Icon(
                                        if (wifiShowPass) Icons.Rounded.VisibilityOff else Icons.Rounded.Visibility,
                                        contentDescription = "Toggle password"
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
                    vm.addWifiNetwork(dialogNet.ssid, if (dialogNet.open) "" else wifiPass, reboot = true)
                    pickedNet = null
                    wifiPass = ""
                    step = 2
                }) { Text("Connect QBit & Continue", fontSize = 12.sp) }
            },
            dismissButton = {
                TextButton(onClick = { pickedNet = null }) {
                    Text("Cancel", fontSize = 12.sp)
                }
            }
        )
    }
}
