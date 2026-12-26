package com.mochi.companion.ui

import android.os.Bundle
import android.view.InputDevice
import android.view.KeyEvent
import android.view.MotionEvent
import androidx.activity.ComponentActivity
import kotlin.math.abs
import androidx.activity.compose.setContent
import androidx.activity.viewModels
import androidx.compose.foundation.BorderStroke
import androidx.compose.foundation.background
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.ExperimentalLayoutApi
import androidx.compose.foundation.layout.FlowRow
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.rounded.Cloud
import androidx.compose.material.icons.rounded.Gamepad
import androidx.compose.material.icons.rounded.Image
import androidx.compose.material.icons.rounded.Movie
import androidx.compose.material.icons.rounded.Settings
import androidx.compose.material.icons.rounded.Wifi
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.Button
import androidx.compose.material3.FilterChip
import androidx.compose.material3.Icon
import androidx.compose.material3.NavigationBar
import androidx.compose.material3.NavigationBarItem
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Scaffold
import androidx.compose.material3.SnackbarHost
import androidx.compose.material3.SnackbarHostState
import androidx.compose.material3.Surface
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.vector.ImageVector
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import com.mochi.companion.data.MOCHI_EMOTIONS
import com.mochi.companion.data.TransportMode

class MainActivity : ComponentActivity() {
    private val vm: MochiViewModel by viewModels()

    private var gpCentered = true
    private var prevHatX = 0f
    private var prevHatY = 0f

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContent {
            MochiTheme {
                MochiCompanionApp(vm)
            }
        }
    }

    override fun onStart() {
        super.onStart()
        vm.setAppForeground(true)
        vm.refreshConnectedGamepad()
    }

    override fun onStop() {
        super.onStop()
        vm.setAppForeground(false)
    }

    override fun onGenericMotionEvent(event: MotionEvent): Boolean {
        if (vm.gamepadEnabled &&
            (event.source and InputDevice.SOURCE_JOYSTICK) == InputDevice.SOURCE_JOYSTICK &&
            event.action == MotionEvent.ACTION_MOVE
        ) {
            vm.refreshConnectedGamepad()
            val rawX = event.getAxisValue(MotionEvent.AXIS_X)
            val rawY = event.getAxisValue(MotionEvent.AXIS_Y)
            val ax = if (abs(rawX) > 0.16f) rawX else 0f
            val ay = if (abs(rawY) > 0.16f) rawY else 0f
            if (ax != 0f || ay != 0f) {
                gpCentered = false
                vm.onGamepadStick(ax, ay)
            } else if (!gpCentered) {
                gpCentered = true
                vm.onGamepadStick(0f, 0f, force = true)
            }

            val hx = event.getAxisValue(MotionEvent.AXIS_HAT_X)
            val hy = event.getAxisValue(MotionEvent.AXIS_HAT_Y)
            if (hy < -0.5f && prevHatY >= -0.5f) vm.setEmotion(1)
            else if (hy > 0.5f && prevHatY <= 0.5f) vm.setEmotion(7)
            else if (hx < -0.5f && prevHatX >= -0.5f) vm.setEmotion(3)
            else if (hx > 0.5f && prevHatX <= 0.5f) vm.setEmotion(2)
            prevHatX = hx
            prevHatY = hy
            return true
        }
        return super.onGenericMotionEvent(event)
    }

    override fun onKeyDown(keyCode: Int, event: KeyEvent): Boolean {
        val isGamepadKey = (event.source and InputDevice.SOURCE_GAMEPAD) == InputDevice.SOURCE_GAMEPAD ||
            (event.source and InputDevice.SOURCE_DPAD) == InputDevice.SOURCE_DPAD
        if (vm.gamepadEnabled && isGamepadKey && event.repeatCount == 0) {
            vm.refreshConnectedGamepad()
            val handled = when (keyCode) {
                KeyEvent.KEYCODE_BUTTON_A -> {
                    if (vm.status.modeId in 2..7) vm.joyTap() else vm.doAction("blink")
                    true
                }
                KeyEvent.KEYCODE_BUTTON_B -> {
                    vm.doAction("tap")
                    true
                }
                KeyEvent.KEYCODE_BUTTON_X -> {
                    vm.doAction("shake")
                    true
                }
                KeyEvent.KEYCODE_BUTTON_Y, KeyEvent.KEYCODE_BUTTON_R1 -> {
                    vm.doAction("next")
                    true
                }
                KeyEvent.KEYCODE_BUTTON_L1 -> {
                    vm.doAction("feed")
                    true
                }
                KeyEvent.KEYCODE_DPAD_UP -> { vm.setEmotion(1); true }
                KeyEvent.KEYCODE_DPAD_DOWN -> { vm.setEmotion(7); true }
                KeyEvent.KEYCODE_DPAD_LEFT -> { vm.setEmotion(3); true }
                KeyEvent.KEYCODE_DPAD_RIGHT -> { vm.setEmotion(2); true }
                else -> false
            }
            if (handled) return true
        }
        return super.onKeyDown(keyCode, event)
    }
}

private enum class AppTab(val label: String, val icon: ImageVector) {
    CONTROL("Control", Icons.Rounded.Gamepad),
    STUDIO("OLED Studio", Icons.Rounded.Image),
    STREAM("Stream & Vault", Icons.Rounded.Movie),
    SYSTEM("System", Icons.Rounded.Settings)
}

@Composable
fun MochiCompanionApp(vm: MochiViewModel) {
    var currentTab by rememberSaveable { mutableIntStateOf(0) }
    var showConnectDialog by remember { mutableStateOf(false) }
    var splashDone by rememberSaveable { mutableStateOf(!vm.showSplash) }
    val snackbarHostState = remember { SnackbarHostState() }

    LaunchedEffect(vm.toastMessage) {
        val msg = vm.toastMessage
        if (msg != null) {
            snackbarHostState.showSnackbar(msg)
            vm.clearToast()
        }
    }

    if (showConnectDialog) {
        ConnectionDialog(
            vm = vm,
            onDismiss = {
                vm.stopLanDiscovery()
                showConnectDialog = false
            }
        )
    }

    Box(modifier = Modifier.fillMaxSize()) {
        Scaffold(
            containerColor = MochiBg,
            snackbarHost = { SnackbarHost(snackbarHostState) },
            topBar = {
                MochiTopBar(vm = vm, onOpenConnect = {
                    vm.startLanDiscovery()
                    showConnectDialog = true
                })
            },
            bottomBar = {
                NavigationBar(containerColor = MochiSurface) {
                    AppTab.entries.forEachIndexed { idx, tab ->
                        NavigationBarItem(
                            selected = currentTab == idx,
                            onClick = { currentTab = idx },
                            icon = { Icon(tab.icon, contentDescription = tab.label) },
                            label = { Text(tab.label, fontSize = 11.sp, maxLines = 1) }
                        )
                    }
                }
            }
        ) { padding ->
            Box(
                modifier = Modifier
                    .fillMaxSize()
                    .padding(padding)
            ) {
                when (AppTab.entries[currentTab]) {
                    AppTab.CONTROL -> ControlScreen(vm)
                    AppTab.STUDIO -> ImageStudioScreen(vm)
                    AppTab.STREAM -> StreamVaultScreen(vm)
                    AppTab.SYSTEM -> SystemScreen(vm)
                }
            }
        }

        if (vm.showOnboardingWizard) {
            OnboardingWizardOverlay(vm)
        }
        if (!splashDone) {
            QBitSplashOverlay(onFinished = { splashDone = true })
        }
    }
}

@Composable
private fun MochiTopBar(vm: MochiViewModel, onOpenConnect: () -> Unit) {
    val st = vm.status
    val emoName = MOCHI_EMOTIONS.getOrNull(st.emotion)?.name ?: "Idle"
    Surface(color = MochiSurface, tonalElevation = 2.dp) {
        Row(
            modifier = Modifier
                .fillMaxWidth()
                .padding(horizontal = 14.dp, vertical = 10.dp),
            verticalAlignment = Alignment.CenterVertically,
            horizontalArrangement = Arrangement.SpaceBetween
        ) {
            Column(modifier = Modifier.weight(1f)) {
                Row(verticalAlignment = Alignment.CenterVertically) {
                    Box(
                        modifier = Modifier
                            .size(9.dp)
                            .clip(CircleShape)
                            .background(if (vm.connected) MochiGreen else MochiRed)
                    )
                    Spacer(Modifier.width(8.dp))
                    Text(
                        text = if (vm.connected) "${st.botName} Companion" else "Mochi Companion",
                        fontWeight = FontWeight.Bold,
                        fontSize = 17.sp,
                        color = MochiText
                    )
                }
                val sub = when (vm.transportMode) {
                    TransportMode.CLOUD -> {
                        val battPart = if (st.battPresent) " • ${st.battPct}%" else ""
                        "$emoName • Cloud$battPart"
                    }
                    TransportMode.LAN -> {
                        val battPart = if (st.battPresent) " • ${st.battPct}%" else ""
                        "$emoName • ${st.ip}$battPart"
                    }
                    TransportMode.OFFLINE -> "Offline Mode (Studio & Vault Ready)"
                }
                Text(sub, color = MochiMuted, fontSize = 12.sp, maxLines = 1)
            }

            val badgeColor = when (vm.transportMode) {
                TransportMode.CLOUD -> MochiViolet
                TransportMode.LAN -> MochiCyan
                TransportMode.OFFLINE -> MochiBorder
            }
            val badgeLabel = when (vm.transportMode) {
                TransportMode.CLOUD -> "CLOUD"
                TransportMode.LAN -> st.mode
                TransportMode.OFFLINE -> "Connect"
            }
            val badgeIcon = if (vm.transportMode == TransportMode.CLOUD) {
                Icons.Rounded.Cloud
            } else {
                Icons.Rounded.Wifi
            }
            Surface(
                shape = RoundedCornerShape(999.dp),
                color = if (vm.connected) badgeColor.copy(alpha = 0.16f) else MochiCardAlt,
                border = BorderStroke(1.dp, badgeColor),
                modifier = Modifier.clickable { onOpenConnect() }
            ) {
                Row(
                    modifier = Modifier.padding(horizontal = 11.dp, vertical = 6.dp),
                    verticalAlignment = Alignment.CenterVertically
                ) {
                    Icon(
                        badgeIcon,
                        contentDescription = "Connection",
                        tint = if (vm.connected) badgeColor else MochiMuted,
                        modifier = Modifier.size(16.dp)
                    )
                    Spacer(Modifier.width(5.dp))
                    Text(
                        text = badgeLabel,
                        color = if (vm.connected) badgeColor else MochiText,
                        fontSize = 12.sp,
                        fontWeight = FontWeight.SemiBold
                    )
                }
            }
        }
    }
}

@OptIn(ExperimentalLayoutApi::class)
@Composable
private fun ConnectionDialog(vm: MochiViewModel, onDismiss: () -> Unit) {
    var hostInput by remember { mutableStateOf(vm.host) }

    AlertDialog(
        onDismissRequest = onDismiss,
        title = { Text("Connect to Mochi") },
        text = {
            Column(verticalArrangement = Arrangement.spacedBy(10.dp)) {
                OutlinedTextField(
                    value = hostInput,
                    onValueChange = { hostInput = it },
                    label = { Text("Hostname or IP") },
                    placeholder = { Text("mochi.local or 192.168.x.x") },
                    singleLine = true,
                    modifier = Modifier.fillMaxWidth()
                )

                Text("Quick Hosts", color = MochiMuted, fontSize = 11.sp)
                FlowRow(
                    horizontalArrangement = Arrangement.spacedBy(6.dp),
                    verticalArrangement = Arrangement.spacedBy(6.dp)
                ) {
                    vm.savedHosts.forEach { h ->
                        FilterChip(
                            selected = hostInput == h,
                            onClick = { hostInput = h },
                            label = { Text(h, fontSize = 11.sp) }
                        )
                    }
                }

                Row(
                    modifier = Modifier.fillMaxWidth(),
                    horizontalArrangement = Arrangement.SpaceBetween,
                    verticalAlignment = Alignment.CenterVertically
                ) {
                    Text(
                        if (vm.isDiscovering) "Scanning LAN (mDNS)..." else "Discovered Devices",
                        color = MochiCyan,
                        fontSize = 12.sp
                    )
                    OutlinedButton(onClick = { vm.startLanDiscovery() }) {
                        Text("Scan", fontSize = 11.sp)
                    }
                }

                if (vm.discoveredDevices.isEmpty()) {
                    Text(
                        "Tap Scan on same Wi-Fi or use mochi.local / 192.168.4.1 (SoftAP).",
                        color = MochiMuted,
                        fontSize = 11.sp
                    )
                } else {
                    Column(verticalArrangement = Arrangement.spacedBy(6.dp)) {
                        vm.discoveredDevices.take(5).forEach { dev ->
                            Surface(
                                shape = RoundedCornerShape(10.dp),
                                color = MochiCardAlt,
                                modifier = Modifier
                                    .fillMaxWidth()
                                    .clickable {
                                        hostInput = dev.host
                                        vm.setTargetHost(dev.host)
                                        onDismiss()
                                    }
                            ) {
                                Row(
                                    modifier = Modifier.padding(10.dp),
                                    horizontalArrangement = Arrangement.SpaceBetween
                                ) {
                                    Text(dev.serviceName, color = Color.White, fontSize = 12.sp)
                                    Text(dev.host, color = MochiCyan, fontSize = 12.sp)
                                }
                            }
                        }
                    }
                }
            }
        },
        confirmButton = {
            Button(onClick = {
                vm.setTargetHost(hostInput)
                onDismiss()
            }) { Text("Connect") }
        },
        dismissButton = {
            TextButton(onClick = onDismiss) { Text("Close") }
        }
    )
}
