package com.mochi.companion.ui

import androidx.compose.animation.AnimatedVisibility
import androidx.compose.foundation.BorderStroke
import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.gestures.detectDragGestures
import androidx.compose.foundation.gestures.detectTapGestures
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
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
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Button
import androidx.compose.material3.ButtonDefaults
import androidx.compose.material3.Card
import androidx.compose.material3.CardDefaults
import androidx.compose.material3.FilterChip
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Slider
import androidx.compose.material3.Surface
import androidx.compose.material3.Switch
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableFloatStateOf
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import com.mochi.companion.data.MOCHI_EMOTIONS
import com.mochi.companion.data.MochiMediaListenerService
import kotlin.math.hypot
import kotlin.math.roundToInt

@OptIn(ExperimentalLayoutApi::class)
@Composable
fun ControlScreen(vm: MochiViewModel) {
    val st = vm.status
    val detectedTrack by MochiMediaListenerService.currentTrackLabel.collectAsState()
    var joyX by remember { mutableFloatStateOf(0f) }
    var joyY by remember { mutableFloatStateOf(0f) }
    var springReturn by remember { mutableStateOf(true) }
    var bannerText by remember { mutableStateOf("") }
    var bannerMs by remember { mutableIntStateOf(3000) }
    var dockRight by remember { mutableStateOf(false) }

    Column(modifier = Modifier.fillMaxSize()) {
        // Optional pinned live OLED face simulator
        Surface(color = MochiSurface, tonalElevation = 3.dp) {
            Column(modifier = Modifier.fillMaxWidth()) {
                Row(
                    modifier = Modifier
                        .fillMaxWidth()
                        .padding(horizontal = 14.dp, vertical = 6.dp),
                    horizontalArrangement = Arrangement.SpaceBetween,
                    verticalAlignment = Alignment.CenterVertically
                ) {
                    Text(
                        text = if (vm.showOledPreview) "Live OLED Preview (Pinned)" else "OLED Preview",
                        fontSize = 12.sp,
                        fontWeight = FontWeight.Medium,
                        color = if (vm.showOledPreview) MochiCyan else MochiMuted
                    )
                    Switch(
                        checked = vm.showOledPreview,
                        onCheckedChange = { vm.toggleOledPreview(it) }
                    )
                }
                AnimatedVisibility(visible = vm.showOledPreview) {
                    LiveOledFacePreview(
                        status = st,
                        tint = vm.oledTint,
                        gazeX = vm.liveGazeX,
                        gazeY = vm.liveGazeY
                    )
                }
            }
        }

        LazyColumn(
            modifier = Modifier
                .fillMaxWidth()
                .weight(1f),
            contentPadding = PaddingValues(14.dp),
            verticalArrangement = Arrangement.spacedBy(12.dp)
        ) {
        // 1. Gaze Joystick + Tap
        item {
            MochiSectionCard(title = "Gaze Joystick") {
                Row(
                    modifier = Modifier.fillMaxWidth(),
                    verticalAlignment = Alignment.CenterVertically,
                    horizontalArrangement = Arrangement.spacedBy(14.dp)
                ) {
                    Box(
                        modifier = Modifier
                            .size(144.dp)
                            .clip(CircleShape)
                            .background(Color(0xFF070B13))
                            .border(1.5.dp, MochiBorder, CircleShape)
                            .pointerInput(springReturn) {
                                detectTapGestures(
                                    onTap = { off ->
                                        val r = size.width / 2f
                                        val maxR = r - 24f
                                        var dx = off.x - r
                                        var dy = off.y - r
                                        val d = hypot(dx, dy)
                                        if (d > maxR && d > 0f) {
                                            dx = dx * maxR / d
                                            dy = dy * maxR / d
                                        }
                                        joyX = (dx / maxR).coerceIn(-1f, 1f)
                                        joyY = (dy / maxR).coerceIn(-1f, 1f)
                                        vm.sendGaze(joyX, joyY, force = true)
                                    }
                                )
                            }
                            .pointerInput(springReturn) {
                                detectDragGestures(
                                    onDrag = { change, _ ->
                                        change.consume()
                                        val r = size.width / 2f
                                        val maxR = r - 24f
                                        var dx = change.position.x - r
                                        var dy = change.position.y - r
                                        val d = hypot(dx, dy)
                                        if (d > maxR && d > 0f) {
                                            dx = dx * maxR / d
                                            dy = dy * maxR / d
                                        }
                                        joyX = (dx / maxR).coerceIn(-1f, 1f)
                                        joyY = (dy / maxR).coerceIn(-1f, 1f)
                                        vm.sendGaze(joyX, joyY, force = false)
                                    },
                                    onDragEnd = {
                                        if (springReturn) {
                                            joyX = 0f
                                            joyY = 0f
                                            vm.centerGaze()
                                        }
                                    },
                                    onDragCancel = {
                                        if (springReturn) {
                                            joyX = 0f
                                            joyY = 0f
                                            vm.centerGaze()
                                        }
                                    }
                                )
                            }
                    ) {
                        Canvas(modifier = Modifier.fillMaxSize()) {
                            val r = size.width / 2f
                            drawLine(MochiBorder, Offset(0f, r), Offset(size.width, r), 1.5f)
                            drawLine(MochiBorder, Offset(r, 0f), Offset(r, size.height), 1.5f)
                            val maxR = r - 24f
                            val kx = r + joyX * maxR
                            val ky = r + joyY * maxR
                            drawCircle(MochiCyan.copy(alpha = 0.25f), radius = 24f, center = Offset(kx, ky))
                            drawCircle(MochiCyan, radius = 15f, center = Offset(kx, ky))
                            drawCircle(Color.White, radius = 15f, center = Offset(kx, ky), style = Stroke(2f))
                        }
                    }

                    Column(
                        modifier = Modifier.weight(1f),
                        verticalArrangement = Arrangement.spacedBy(8.dp)
                    ) {
                        Text(
                            text = "X: %.2f | Y: %.2f".format(joyX, joyY),
                            color = MochiMuted,
                            fontSize = 12.sp
                        )
                        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                            OutlinedButton(
                                onClick = {
                                    joyX = 0f
                                    joyY = 0f
                                    vm.centerGaze()
                                },
                                modifier = Modifier.weight(1f),
                                contentPadding = PaddingValues(horizontal = 8.dp, vertical = 8.dp)
                            ) {
                                Text("Center", fontSize = 12.sp)
                            }
                            Button(
                                onClick = { vm.joyTap() },
                                modifier = Modifier.weight(1f),
                                contentPadding = PaddingValues(horizontal = 8.dp, vertical = 8.dp)
                            ) {
                                Text("Tap", fontSize = 12.sp)
                            }
                        }
                        Row(
                            modifier = Modifier.fillMaxWidth(),
                            horizontalArrangement = Arrangement.SpaceBetween,
                            verticalAlignment = Alignment.CenterVertically
                        ) {
                            Text("Spring Return", fontSize = 13.sp, color = MochiText)
                            Switch(checked = springReturn, onCheckedChange = { springReturn = it })
                        }
                    }
                }
            }
        }

        // 1b. Phone IMU Tilt & Bluetooth / USB Gamepad Controller
        item {
            MochiSectionCard(title = "Phone Tilt & Gamepad Controller") {
                Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
                    Row(
                        modifier = Modifier.fillMaxWidth(),
                        horizontalArrangement = Arrangement.SpaceBetween,
                        verticalAlignment = Alignment.CenterVertically
                    ) {
                        Column(modifier = Modifier.weight(1f)) {
                            Text("Phone Tilt", fontSize = 13.sp, color = MochiText)
                            Text(
                                text = if (vm.phoneTiltEnabled) {
                                    "X: %.2f | Y: %.2f".format(vm.phoneTiltX, vm.phoneTiltY)
                                } else {
                                    "Tilt for gaze & games"
                                },
                                fontSize = 11.sp,
                                color = if (vm.phoneTiltEnabled) MochiCyan else MochiMuted
                            )
                        }
                        Switch(
                            checked = vm.phoneTiltEnabled,
                            onCheckedChange = { vm.togglePhoneTilt(it) }
                        )
                    }

                    if (vm.phoneTiltEnabled) {
                        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                            OutlinedButton(
                                onClick = { vm.recenterPhoneTilt() },
                                modifier = Modifier.weight(1f)
                            ) { Text("Re-Center Tilt", fontSize = 12.sp) }
                            Button(
                                onClick = { vm.joyTap() },
                                modifier = Modifier.weight(1f)
                            ) { Text("Tap / Fire", fontSize = 12.sp) }
                        }
                        Text(
                            "Tilt Sensitivity: ${(vm.phoneTiltSensitivity * 100).roundToInt()}%",
                            fontSize = 11.sp,
                            color = MochiMuted
                        )
                        Slider(
                            value = vm.phoneTiltSensitivity,
                            onValueChange = { vm.updatePhoneTiltSensitivity(it) },
                            valueRange = 0.5f..2.0f
                        )
                    }

                    Row(
                        modifier = Modifier.fillMaxWidth(),
                        horizontalArrangement = Arrangement.SpaceBetween,
                        verticalAlignment = Alignment.CenterVertically
                    ) {
                        Column(modifier = Modifier.weight(1f)) {
                            Text("Xbox / Bluetooth Gamepad", fontSize = 13.sp, color = MochiText)
                            Text(
                                text = when {
                                    !vm.gamepadEnabled -> "Off (A:Tap/Blink  B:Boop  X:Shake  Y:Next  Stick:Gaze/Tilt)"
                                    vm.connectedGamepadName != null -> "Active: ${vm.connectedGamepadName}"
                                    else -> "Listening — pair or press any button on controller"
                                },
                                fontSize = 11.sp,
                                color = if (vm.gamepadEnabled && vm.connectedGamepadName != null) MochiGreen else MochiMuted
                            )
                        }
                        Switch(
                            checked = vm.gamepadEnabled,
                            onCheckedChange = { vm.toggleGamepad(it) }
                        )
                    }
                }
            }
        }

        // 2. Expressions
        item {
            MochiSectionCard(title = "Expressions (12 Moods)") {
                Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
                    MOCHI_EMOTIONS.chunked(3).forEach { row ->
                        Row(
                            modifier = Modifier.fillMaxWidth(),
                            horizontalArrangement = Arrangement.spacedBy(8.dp)
                        ) {
                            row.forEach { emo ->
                                val active = vm.connected && st.emotion == emo.id
                                OutlinedButton(
                                    onClick = { vm.setEmotion(emo.id) },
                                    modifier = Modifier.weight(1f),
                                    shape = RoundedCornerShape(10.dp),
                                    border = BorderStroke(
                                        1.dp,
                                        if (active) MochiCyan else MochiBorder
                                    ),
                                    colors = ButtonDefaults.outlinedButtonColors(
                                        containerColor = if (active) MochiCyan.copy(alpha = 0.22f) else MochiCardAlt,
                                        contentColor = if (active) MochiCyan else MochiText
                                    ),
                                    contentPadding = PaddingValues(horizontal = 4.dp, vertical = 8.dp)
                                ) {
                                    Text(emo.name, fontSize = 12.sp, maxLines = 1)
                                }
                            }
                        }
                    }

                    Spacer(Modifier.height(4.dp))
                    Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                        Button(onClick = { vm.doAction("feed") }, modifier = Modifier.weight(1f)) {
                            Text("Feed", fontSize = 12.sp, maxLines = 1)
                        }
                        Button(onClick = { vm.doAction("drink") }, modifier = Modifier.weight(1f)) {
                            Text("Hydrate", fontSize = 12.sp, maxLines = 1)
                        }
                        OutlinedButton(onClick = { vm.doAction("blink") }, modifier = Modifier.weight(1f)) {
                            Text("Blink", fontSize = 12.sp)
                        }
                    }
                    Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                        Button(onClick = { vm.doAction("tap") }, modifier = Modifier.weight(1f)) {
                            Text("Boop", fontSize = 12.sp)
                        }
                        Button(onClick = { vm.doAction("shake") }, modifier = Modifier.weight(1f)) {
                            Text("Shake", fontSize = 12.sp)
                        }
                        OutlinedButton(onClick = { vm.doAction("wake") }, modifier = Modifier.weight(1f)) {
                            Text("Wake", fontSize = 12.sp)
                        }
                    }
                    Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                        FilterChip(
                            selected = st.living,
                            onClick = { vm.doAction("living") },
                            label = { Text("Living: ${if (st.living) "ON" else "OFF"}") },
                            modifier = Modifier.weight(1f)
                        )
                        FilterChip(
                            selected = st.autoDemo,
                            onClick = { vm.doAction("autodemo") },
                            label = { Text("Demo: ${if (st.autoDemo) "ON" else "OFF"}") },
                            modifier = Modifier.weight(1f)
                        )
                    }
                }
            }
        }

        // 3. Comic Speech Bubble Messenger
        item {
            MochiSectionCard(title = "Comic Speech Bubble") {
                Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
                    OutlinedTextField(
                        value = bannerText,
                        onValueChange = { if (it.length <= 23) bannerText = it },
                        label = { Text("Message (max 23 chars)") },
                        singleLine = true,
                        modifier = Modifier.fillMaxWidth()
                    )
                    Row(
                        modifier = Modifier.fillMaxWidth(),
                        horizontalArrangement = Arrangement.spacedBy(6.dp),
                        verticalAlignment = Alignment.CenterVertically
                    ) {
                        listOf(2000 to "2s", 4000 to "4s", 8000 to "8s").forEach { (ms, lbl) ->
                            FilterChip(
                                selected = bannerMs == ms,
                                onClick = { bannerMs = ms },
                                label = { Text(lbl, fontSize = 11.sp) }
                            )
                        }
                        FilterChip(
                            selected = dockRight,
                            onClick = { dockRight = !dockRight },
                            label = { Text(if (dockRight) "Right" else "Left", fontSize = 11.sp) }
                        )
                        Spacer(Modifier.weight(1f))
                        Button(onClick = { vm.sendBanner(bannerText, bannerMs, dockRight) }) {
                            Text("Send")
                        }
                    }
                    FlowRow(
                        horizontalArrangement = Arrangement.spacedBy(6.dp),
                        verticalArrangement = Arrangement.spacedBy(6.dp)
                    ) {
                        listOf("HI MOCHI!", "LOVE U <3", "CODING...", "BRB", "FEED ME!").forEach { phrase ->
                            FilterChip(
                                selected = false,
                                onClick = {
                                    bannerText = phrase
                                    vm.sendBanner(phrase, bannerMs, dockRight)
                                },
                                label = { Text(phrase, fontSize = 11.sp) }
                            )
                        }
                    }
                }
            }
        }

        // 4. Karaoke Mode & Auto Song Sniffer
        item {
            val hasAccess = vm.hasNotificationAccess()
            MochiSectionCard(title = "Karaoke & Song Sniffer") {
                Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
                    Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                        Button(
                            onClick = { vm.toggleKaraoke(!st.karaoke, detectedTrack) },
                            colors = ButtonDefaults.buttonColors(
                                containerColor = if (st.karaoke) MochiViolet else MochiCyan
                            ),
                            modifier = Modifier.weight(1f)
                        ) {
                            Text(if (st.karaoke) "Stop Singing" else "Karaoke Sing", fontSize = 12.sp)
                        }
                    }
                    Row(
                        modifier = Modifier.fillMaxWidth(),
                        horizontalArrangement = Arrangement.SpaceBetween,
                        verticalAlignment = Alignment.CenterVertically
                    ) {
                        Column(modifier = Modifier.weight(1f)) {
                            Text("Auto Song Sniffer", fontSize = 13.sp, color = MochiText)
                            Text(
                                text = when {
                                    detectedTrack != null -> "Playing: $detectedTrack"
                                    vm.karaokeSnifferEnabled && !hasAccess -> "Needs Notification Access"
                                    vm.karaokeSnifferEnabled -> "Listening for media playback"
                                    else -> "Zero-polling OS media hook"
                                },
                                fontSize = 11.sp,
                                color = if (detectedTrack != null) MochiGreen else MochiMuted
                            )
                        }
                        Switch(
                            checked = vm.karaokeSnifferEnabled,
                            onCheckedChange = { vm.toggleKaraokeSniffer(it) }
                        )
                    }
                    if (vm.karaokeSnifferEnabled && !hasAccess) {
                        OutlinedButton(
                            onClick = { vm.openNotificationAccess() },
                            modifier = Modifier.fillMaxWidth()
                        ) { Text("Grant Notification Access", fontSize = 12.sp) }
                        Text(
                            text = "Android 13+: if blocked, open App Info \u2192 \u22EE \u2192 Allow restricted settings first.",
                            color = MochiMuted,
                            fontSize = 10.sp
                        )
                    }
                }
            }
        }

        // 5. Desk Buddy, Macros, Clock & Mini-Games
        item {
            MochiSectionCard(title = "Emote Macros, Clock & Pomodoro") {
                Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
                    Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                        OutlinedButton(onClick = { vm.playMacro(0) }, modifier = Modifier.weight(1f)) { Text("Wake Up", fontSize = 12.sp) }
                        OutlinedButton(onClick = { vm.playMacro(1) }, modifier = Modifier.weight(1f)) { Text("Tsundere", fontSize = 12.sp) }
                        OutlinedButton(onClick = { vm.playMacro(2) }, modifier = Modifier.weight(1f)) { Text("Sugar Rush", fontSize = 12.sp) }
                    }
                    Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                        OutlinedButton(onClick = { vm.playMacro(3) }, modifier = Modifier.weight(1f)) { Text("Sus Scan", fontSize = 12.sp) }
                        OutlinedButton(onClick = { vm.playMacro(4) }, modifier = Modifier.weight(1f)) { Text("Cheer", fontSize = 12.sp) }
                        OutlinedButton(onClick = { vm.playMacro(5) }, modifier = Modifier.weight(1f)) { Text("Peek", fontSize = 12.sp) }
                    }
                    val pomoTxt = if (st.pomodoroActive) {
                        val prefix = if (st.pomodoroBreak) "BREAK" else "FOCUS"
                        "$prefix %02d:%02d".format(st.pomodoroSec / 60, st.pomodoroSec % 60)
                    } else "READY"
                    Row(
                        modifier = Modifier.fillMaxWidth(),
                        horizontalArrangement = Arrangement.SpaceBetween,
                        verticalAlignment = Alignment.CenterVertically
                    ) {
                        Text("Pomodoro Timer", color = MochiMuted, fontSize = 13.sp)
                        Text(
                            pomoTxt,
                            color = if (st.pomodoroBreak) MochiGreen else MochiCyan,
                            fontWeight = FontWeight.Bold,
                            fontSize = 14.sp
                        )
                    }
                    FlowRow(
                        horizontalArrangement = Arrangement.spacedBy(6.dp),
                        verticalArrangement = Arrangement.spacedBy(6.dp)
                    ) {
                        listOf(5, 15, 25, 45).forEach { m ->
                            Button(onClick = { vm.startPomodoro(m) }) { Text("${m}m", fontSize = 12.sp) }
                        }
                        OutlinedButton(onClick = { vm.startPomodoro(0) }) { Text("Stop", fontSize = 12.sp) }
                        FilterChip(
                            selected = st.clockActive,
                            onClick = { vm.toggleClock(!st.clockActive) },
                            label = { Text("Clock") }
                        )
                    }
                }
            }
        }

        item {
            MochiSectionCard(title = "Mini-Games Arcade") {
                Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
                    Text(
                        text = "Best • Jump:${st.bestJump} Flap:${st.bestFlappy} Stack:${st.bestStack} Brk:${st.bestBreakout} Spc:${st.bestSpace}",
                        color = MochiMuted,
                        fontSize = 11.sp
                    )
                    Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                        Button(onClick = { vm.gameCmd("jump") }, modifier = Modifier.weight(1f)) { Text("Jump", fontSize = 12.sp) }
                        Button(onClick = { vm.gameCmd("reflex") }, modifier = Modifier.weight(1f)) { Text("Reflex", fontSize = 12.sp) }
                        Button(onClick = { vm.gameCmd("flappy") }, modifier = Modifier.weight(1f)) { Text("Flappy", fontSize = 12.sp) }
                    }
                    Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                        Button(onClick = { vm.gameCmd("stacker") }, modifier = Modifier.weight(1f)) { Text("Stacker", fontSize = 12.sp) }
                        Button(onClick = { vm.gameCmd("breakout") }, modifier = Modifier.weight(1f)) { Text("Breakout", fontSize = 12.sp) }
                        Button(onClick = { vm.gameCmd("space") }, modifier = Modifier.weight(1f)) { Text("Space", fontSize = 12.sp) }
                    }
                    Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                        Button(
                            onClick = { vm.gameCmd("tap") },
                            modifier = Modifier.weight(1f),
                            colors = ButtonDefaults.buttonColors(containerColor = MochiViolet)
                        ) { Text("Tap / Jump / Fire", fontSize = 12.sp) }
                        OutlinedButton(onClick = { vm.gameCmd("face") }, modifier = Modifier.weight(1f)) {
                            Text("Back to Face", fontSize = 12.sp)
                        }
                    }
                }
            }
        }
        }
    }
}

@Composable
fun MochiSectionCard(
    title: String,
    content: @Composable () -> Unit
) {
    Card(
        modifier = Modifier.fillMaxWidth(),
        shape = RoundedCornerShape(16.dp),
        colors = CardDefaults.cardColors(containerColor = MochiCard),
        border = BorderStroke(1.dp, MochiBorder)
    ) {
        Column(modifier = Modifier.padding(14.dp)) {
            Text(
                text = title.uppercase(),
                color = MochiMuted,
                fontSize = 11.sp,
                fontWeight = FontWeight.SemiBold,
                letterSpacing = 0.8.sp
            )
            Spacer(Modifier.height(10.dp))
            content()
        }
    }
}
