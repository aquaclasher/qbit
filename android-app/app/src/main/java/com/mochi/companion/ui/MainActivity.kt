package com.mochi.companion.ui

import android.os.Bundle
import androidx.activity.ComponentActivity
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

class MainActivity : ComponentActivity() {
    private val vm: MochiViewModel by viewModels()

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
    }

    override fun onStop() {
        super.onStop()
        vm.setAppForeground(false)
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
                val sub = if (vm.connected) {
                    val battPart = if (st.battPresent) " • ${st.battPct}%" else ""
                    "$emoName • ${st.ip}$battPart"
                } else {
                    "Offline Mode (Studio & Vault Ready)"
                }
                Text(sub, color = MochiMuted, fontSize = 12.sp, maxLines = 1)
            }

            Surface(
                shape = RoundedCornerShape(999.dp),
                color = if (vm.connected) MochiCyan.copy(alpha = 0.16f) else MochiCardAlt,
                border = BorderStroke(1.dp, if (vm.connected) MochiCyan else MochiBorder),
                modifier = Modifier.clickable { onOpenConnect() }
            ) {
                Row(
                    modifier = Modifier.padding(horizontal = 11.dp, vertical = 6.dp),
                    verticalAlignment = Alignment.CenterVertically
                ) {
                    Icon(
                        Icons.Rounded.Wifi,
                        contentDescription = "Connection",
                        tint = if (vm.connected) MochiCyan else MochiMuted,
                        modifier = Modifier.size(16.dp)
                    )
                    Spacer(Modifier.width(5.dp))
                    Text(
                        text = if (vm.connected) st.mode else "Connect",
                        color = if (vm.connected) MochiCyan else MochiText,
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
