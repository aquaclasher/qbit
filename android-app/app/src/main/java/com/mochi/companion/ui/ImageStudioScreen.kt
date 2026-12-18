package com.mochi.companion.ui

import android.net.Uri
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.Image
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.gestures.detectDragGestures
import androidx.compose.foundation.gestures.detectTapGestures
import androidx.compose.foundation.gestures.detectTransformGestures
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.ExperimentalLayoutApi
import androidx.compose.foundation.layout.FlowRow
import androidx.compose.foundation.layout.PaddingValues
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.aspectRatio
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.rounded.ExpandLess
import androidx.compose.material.icons.rounded.ExpandMore
import androidx.compose.material.icons.rounded.Lock
import androidx.compose.material.icons.rounded.LockOpen
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.Button
import androidx.compose.material3.FilterChip
import androidx.compose.material3.HorizontalDivider
import androidx.compose.material3.Icon
import androidx.compose.material3.IconButton
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Slider
import androidx.compose.material3.Surface
import androidx.compose.material3.Switch
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.FilterQuality
import androidx.compose.ui.graphics.asImageBitmap
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.layout.ContentScale
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import com.mochi.companion.data.OledTint
import com.mochi.companion.imaging.ImagePreset
import com.mochi.companion.imaging.OledAlgo
import com.mochi.companion.imaging.OledImageConverter
import kotlin.math.roundToInt

@OptIn(ExperimentalLayoutApi::class)
@Composable
fun ImageStudioScreen(vm: MochiViewModel) {
    val picker = rememberLauncherForActivityResult(ActivityResultContracts.GetContent()) { uri: Uri? ->
        if (uri != null) vm.loadImageFromUri(uri)
    }

    var drawUnlocked by remember { mutableStateOf(false) }
    var previewCollapsed by remember { mutableStateOf(false) }
    var drawWhite by remember { mutableStateOf(true) }
    var brushRadius by remember { mutableIntStateOf(1) }
    var showSaveDialog by remember { mutableStateOf(false) }
    var stickerName by remember { mutableStateOf("") }

    val params = vm.convertParams
    val rev = vm.frameRev
    val previewBmp = remember(rev, vm.oledTint) {
        OledImageConverter.frameToPreviewBitmap(
            vm.currentFrame,
            onColor = vm.oledTint.colorHex.toInt()
        ).asImageBitmap()
    }

    if (showSaveDialog) {
        AlertDialog(
            onDismissRequest = { showSaveDialog = false },
            title = { Text("Save Sticker to Offline Vault") },
            text = {
                OutlinedTextField(
                    value = stickerName,
                    onValueChange = { stickerName = it },
                    label = { Text("Sticker Name") },
                    singleLine = true
                )
            },
            confirmButton = {
                Button(onClick = {
                    vm.saveStudioStickerToVault(stickerName)
                    stickerName = ""
                    showSaveDialog = false
                }) { Text("Save") }
            },
            dismissButton = {
                TextButton(onClick = { showSaveDialog = false }) { Text("Cancel") }
            }
        )
    }

    Column(modifier = Modifier.fillMaxSize()) {
        // Pinned Sticky OLED Stage — stays visible while scrolling tuning controls
        Surface(color = MochiSurface, tonalElevation = 4.dp) {
            Column(
                modifier = Modifier
                    .fillMaxWidth()
                    .padding(horizontal = 14.dp, vertical = 10.dp),
                verticalArrangement = Arrangement.spacedBy(8.dp)
            ) {
                Row(
                    modifier = Modifier.fillMaxWidth(),
                    horizontalArrangement = Arrangement.SpaceBetween,
                    verticalAlignment = Alignment.CenterVertically
                ) {
                    Text(
                        text = if (drawUnlocked) "OLED STUDIO • DRAW MODE" else "OLED STUDIO • PINCH & DRAG TO FRAME",
                        color = if (drawUnlocked) MochiAmber else MochiCyan,
                        fontSize = 11.sp,
                        fontWeight = FontWeight.SemiBold,
                        letterSpacing = 0.6.sp
                    )
                    IconButton(
                        onClick = { previewCollapsed = !previewCollapsed },
                        modifier = Modifier.size(28.dp)
                    ) {
                        Icon(
                            imageVector = if (previewCollapsed) Icons.Rounded.ExpandMore else Icons.Rounded.ExpandLess,
                            contentDescription = "Toggle Preview",
                            tint = MochiMuted
                        )
                    }
                }

                if (!previewCollapsed) {
                    Box(
                        modifier = Modifier
                            .fillMaxWidth()
                            .aspectRatio(2f)
                            .clip(RoundedCornerShape(12.dp))
                            .background(Color(0xFF04070D))
                            .border(
                                2.dp,
                                if (drawUnlocked) MochiAmber else MochiBorder,
                                RoundedCornerShape(12.dp)
                            )
                            .pointerInput(drawUnlocked, drawWhite, brushRadius) {
                                if (!drawUnlocked) {
                                    detectTransformGestures { _, pan, zoomChange, _ ->
                                        val dxNorm = pan.x / (size.width / 2f).coerceAtLeast(1f)
                                        val dyNorm = pan.y / (size.height / 2f).coerceAtLeast(1f)
                                        vm.updateConvertParams { cur ->
                                            cur.copy(
                                                zoom = (cur.zoom * zoomChange).coerceIn(0.4f, 4.0f),
                                                panX = (cur.panX + dxNorm).coerceIn(-1.5f, 1.5f),
                                                panY = (cur.panY + dyNorm).coerceIn(-1.5f, 1.5f)
                                            )
                                        }
                                    }
                                } else {
                                    detectTapGestures { off ->
                                        vm.pushUndoCheckpoint()
                                        val px = ((off.x / size.width) * OledImageConverter.WIDTH).toInt().coerceIn(0, 127)
                                        val py = ((off.y / size.height) * OledImageConverter.HEIGHT).toInt().coerceIn(0, 63)
                                        vm.paintPixel(px, py, drawWhite, brushRadius)
                                    }
                                }
                            }
                            .then(
                                if (drawUnlocked) {
                                    Modifier.pointerInput(drawWhite, brushRadius) {
                                        detectDragGestures(
                                            onDragStart = { vm.pushUndoCheckpoint() },
                                            onDrag = { change, _ ->
                                                change.consume()
                                                val px = ((change.position.x / size.width) * OledImageConverter.WIDTH).toInt().coerceIn(0, 127)
                                                val py = ((change.position.y / size.height) * OledImageConverter.HEIGHT).toInt().coerceIn(0, 63)
                                                vm.paintPixel(px, py, drawWhite, brushRadius)
                                            }
                                        )
                                    }
                                } else Modifier
                            )
                    ) {
                        Image(
                            bitmap = previewBmp,
                            contentDescription = "128x64 OLED Preview",
                            modifier = Modifier.fillMaxSize(),
                            contentScale = ContentScale.FillBounds,
                            filterQuality = FilterQuality.None
                        )
                    }
                }

                // Pinned quick bar
                Row(
                    modifier = Modifier.fillMaxWidth(),
                    horizontalArrangement = Arrangement.spacedBy(6.dp),
                    verticalAlignment = Alignment.CenterVertically
                ) {
                    Button(
                        onClick = { picker.launch("image/*") },
                        modifier = Modifier.weight(1f),
                        contentPadding = PaddingValues(horizontal = 6.dp, vertical = 6.dp)
                    ) { Text("Pick", fontSize = 11.sp, maxLines = 1) }

                    Button(
                        onClick = { vm.sendStudioFrameToMochi() },
                        modifier = Modifier.weight(1f),
                        enabled = vm.connected,
                        contentPadding = PaddingValues(horizontal = 6.dp, vertical = 6.dp)
                    ) { Text("Send", fontSize = 11.sp, maxLines = 1) }

                    FilterChip(
                        selected = drawUnlocked,
                        onClick = { drawUnlocked = !drawUnlocked },
                        leadingIcon = {
                            Icon(
                                imageVector = if (drawUnlocked) Icons.Rounded.LockOpen else Icons.Rounded.Lock,
                                contentDescription = "Draw Lock",
                                modifier = Modifier.size(14.dp)
                            )
                        },
                        label = { Text(if (drawUnlocked) "Draw" else "Frame", fontSize = 11.sp, maxLines = 1) }
                    )

                    OutlinedButton(
                        onClick = { showSaveDialog = true },
                        contentPadding = PaddingValues(horizontal = 8.dp, vertical = 6.dp)
                    ) { Text("Save", fontSize = 11.sp, maxLines = 1) }

                    OutlinedButton(
                        onClick = { vm.clearMochiOled() },
                        enabled = vm.connected,
                        contentPadding = PaddingValues(horizontal = 8.dp, vertical = 6.dp)
                    ) { Text("Face", fontSize = 11.sp, maxLines = 1) }
                }
            }
            HorizontalDivider(color = MochiBorder)
        }

        // Scrollable controls underneath the pinned OLED preview
        LazyColumn(
            modifier = Modifier
                .fillMaxWidth()
                .weight(1f),
            contentPadding = PaddingValues(14.dp),
            verticalArrangement = Arrangement.spacedBy(12.dp)
        ) {
            // Draw / Erase Brush Card
            item {
                MochiSectionCard(
                    title = if (drawUnlocked) "Pixel Touch-Up Brush (Unlocked)" else "Pixel Touch-Up Brush (Locked — Safe to Pinch/Drag)"
                ) {
                    Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
                        Row(
                            modifier = Modifier.fillMaxWidth(),
                            horizontalArrangement = Arrangement.spacedBy(6.dp),
                            verticalAlignment = Alignment.CenterVertically
                        ) {
                            FilterChip(
                                selected = drawUnlocked,
                                onClick = { drawUnlocked = !drawUnlocked },
                                label = { Text(if (drawUnlocked) "Lock Draw" else "Unlock Draw", fontSize = 11.sp) }
                            )
                            FilterChip(
                                selected = drawWhite,
                                onClick = { drawWhite = true; drawUnlocked = true },
                                label = { Text("Draw", fontSize = 11.sp) }
                            )
                            FilterChip(
                                selected = !drawWhite,
                                onClick = { drawWhite = false; drawUnlocked = true },
                                label = { Text("Erase", fontSize = 11.sp) }
                            )
                            FilterChip(
                                selected = brushRadius == 2,
                                onClick = { brushRadius = if (brushRadius == 1) 2 else 1 },
                                label = { Text("${brushRadius}px", fontSize = 11.sp) }
                            )
                        }
                        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                            OutlinedButton(
                                onClick = { vm.undoPixelEdit() },
                                enabled = vm.canUndo,
                                modifier = Modifier.weight(1f)
                            ) { Text("Undo", fontSize = 12.sp) }
                            OutlinedButton(
                                onClick = { vm.redoPixelEdit() },
                                enabled = vm.canRedo,
                                modifier = Modifier.weight(1f)
                            ) { Text("Redo", fontSize = 12.sp) }
                            OutlinedButton(
                                onClick = { vm.clearStudioCanvas() },
                                modifier = Modifier.weight(1f)
                            ) { Text("Blank", fontSize = 12.sp) }
                        }
                        FlowRow(
                            horizontalArrangement = Arrangement.spacedBy(6.dp),
                            verticalArrangement = Arrangement.spacedBy(6.dp)
                        ) {
                            OledTint.entries.forEach { t ->
                                FilterChip(
                                    selected = vm.oledTint == t,
                                    onClick = { vm.setOledDisplayTint(t) },
                                    label = { Text(t.label, fontSize = 11.sp) }
                                )
                            }
                        }
                    }
                }
            }

            // Smart Presets & 7 1-Bit Engines
            item {
                MochiSectionCard(title = "OLED Engine & Presets") {
                    Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
                        Text("Quick Presets", color = MochiMuted, fontSize = 11.sp)
                        FlowRow(
                            horizontalArrangement = Arrangement.spacedBy(6.dp),
                            verticalArrangement = Arrangement.spacedBy(6.dp)
                        ) {
                            ImagePreset.entries.forEach { preset ->
                                FilterChip(
                                    selected = false,
                                    onClick = { vm.applyImagePreset(preset) },
                                    label = { Text(preset.label, fontSize = 11.sp) }
                                )
                            }
                        }

                        Text("Dither / Edge Mode", color = MochiMuted, fontSize = 11.sp)
                        FlowRow(
                            horizontalArrangement = Arrangement.spacedBy(6.dp),
                            verticalArrangement = Arrangement.spacedBy(6.dp)
                        ) {
                            OledAlgo.entries.forEach { algo ->
                                FilterChip(
                                    selected = params.algo == algo,
                                    onClick = { vm.updateConvertParams { it.copy(algo = algo) } },
                                    label = { Text(algo.label, fontSize = 11.sp) }
                                )
                            }
                        }
                        if (vm.statsForNerds) {
                            Text(params.algo.hint, color = MochiCyan, fontSize = 11.sp)
                        }
                    }
                }
            }

            // Fine Crop / Zoom / Pan / Rotate
            item {
                MochiSectionCard(title = "Crop, Zoom & Framing") {
                    Column(verticalArrangement = Arrangement.spacedBy(4.dp)) {
                        Row(
                            modifier = Modifier.fillMaxWidth(),
                            horizontalArrangement = Arrangement.SpaceBetween,
                            verticalAlignment = Alignment.CenterVertically
                        ) {
                            Text("Fill Frame (Crop to 2:1)", fontSize = 13.sp)
                            Switch(
                                checked = params.fitCover,
                                onCheckedChange = { c -> vm.updateConvertParams { it.copy(fitCover = c) } }
                            )
                        }
                        StudioSlider("Zoom", params.zoom, 0.4f..4.0f, "${"%.2f".format(params.zoom)}x") { v ->
                            vm.updateConvertParams { it.copy(zoom = v) }
                        }
                        StudioSlider("Pan X", params.panX, -1.5f..1.5f, "${(params.panX * 100).roundToInt()}%") { v ->
                            vm.updateConvertParams { it.copy(panX = v) }
                        }
                        StudioSlider("Pan Y", params.panY, -1.5f..1.5f, "${(params.panY * 100).roundToInt()}%") { v ->
                            vm.updateConvertParams { it.copy(panY = v) }
                        }
                        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                            OutlinedButton(
                                onClick = {
                                    vm.updateConvertParams { it.copy(rotationDeg = (it.rotationDeg + 90f) % 360f) }
                                },
                                modifier = Modifier.weight(1f)
                            ) { Text("Rotate 90\u00B0 (${params.rotationDeg.roundToInt()}\u00B0)", fontSize = 12.sp) }
                            OutlinedButton(
                                onClick = {
                                    vm.updateConvertParams { it.copy(zoom = 1f, panX = 0f, panY = 0f, rotationDeg = 0f) }
                                },
                                modifier = Modifier.weight(1f)
                            ) { Text("Reset Crop", fontSize = 12.sp) }
                        }
                    }
                }
            }

            // Image Enhancement & Cleanup
            item {
                MochiSectionCard(title = "Sharpness, Tone & Cleanup") {
                    Column(verticalArrangement = Arrangement.spacedBy(4.dp)) {
                        StudioSlider("Sharpen (Eyes/Edges)", params.sharpen, 0f..1.4f, "${(params.sharpen * 100).roundToInt()}%") { v ->
                            vm.updateConvertParams { it.copy(sharpen = v) }
                        }
                        StudioSlider("Local Contrast (CLAHE)", params.localContrast, 0f..1f, "${(params.localContrast * 100).roundToInt()}%") { v ->
                            vm.updateConvertParams { it.copy(localContrast = v) }
                        }
                        StudioSlider("Contrast", params.contrast, 0.5f..2.2f, "${"%.2f".format(params.contrast)}") { v ->
                            vm.updateConvertParams { it.copy(contrast = v) }
                        }
                        StudioSlider("Brightness", params.brightness, -75f..75f, "${params.brightness.roundToInt()}") { v ->
                            vm.updateConvertParams { it.copy(brightness = v) }
                        }
                        StudioSlider("Threshold Bias", params.thresholdOffset, -55f..55f, "${params.thresholdOffset.roundToInt()}") { v ->
                            vm.updateConvertParams { it.copy(thresholdOffset = v) }
                        }

                        Row(
                            modifier = Modifier.fillMaxWidth(),
                            horizontalArrangement = Arrangement.SpaceBetween,
                            verticalAlignment = Alignment.CenterVertically
                        ) {
                            Text("Despeckle (Remove Stray Noise)", fontSize = 13.sp)
                            Switch(
                                checked = params.despeckle,
                                onCheckedChange = { c -> vm.updateConvertParams { it.copy(despeckle = c) } }
                            )
                        }
                        Row(
                            modifier = Modifier.fillMaxWidth(),
                            horizontalArrangement = Arrangement.SpaceBetween,
                            verticalAlignment = Alignment.CenterVertically
                        ) {
                            Text("Thicken White Lines", fontSize = 13.sp)
                            Switch(
                                checked = params.thicken,
                                onCheckedChange = { c -> vm.updateConvertParams { it.copy(thicken = c) } }
                            )
                        }
                        Row(
                            modifier = Modifier.fillMaxWidth(),
                            horizontalArrangement = Arrangement.SpaceBetween,
                            verticalAlignment = Alignment.CenterVertically
                        ) {
                            Text("Invert Polarity", fontSize = 13.sp)
                            Switch(
                                checked = params.invert,
                                onCheckedChange = {
                                    if (vm.hasSourceImage) {
                                        vm.updateConvertParams { p -> p.copy(invert = !p.invert) }
                                    } else {
                                        vm.invertCurrentFrame()
                                    }
                                }
                            )
                        }
                    }
                }
            }
        }
    }
}

@Composable
fun StudioSlider(
    label: String,
    value: Float,
    range: ClosedFloatingPointRange<Float>,
    valueLabel: String,
    onChange: (Float) -> Unit
) {
    Column {
        Row(modifier = Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.SpaceBetween) {
            Text(label, fontSize = 12.sp, color = MochiText)
            Text(valueLabel, fontSize = 12.sp, color = MochiCyan)
        }
        Slider(value = value, onValueChange = onChange, valueRange = range)
    }
}
