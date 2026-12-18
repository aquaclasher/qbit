package com.mochi.companion.ui

import android.net.Uri
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.BorderStroke
import androidx.compose.foundation.Image
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.gestures.detectTransformGestures
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.ExperimentalLayoutApi
import androidx.compose.foundation.layout.FlowRow
import androidx.compose.foundation.layout.PaddingValues
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.aspectRatio
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.rounded.ExpandLess
import androidx.compose.material.icons.rounded.ExpandMore
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.Button
import androidx.compose.material3.ButtonDefaults
import androidx.compose.material3.Card
import androidx.compose.material3.CardDefaults
import androidx.compose.material3.FilterChip
import androidx.compose.material3.HorizontalDivider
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
import androidx.compose.runtime.getValue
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
import com.mochi.companion.data.VaultItemType
import com.mochi.companion.imaging.OledAlgo
import com.mochi.companion.imaging.OledImageConverter
import kotlin.math.roundToInt

@OptIn(ExperimentalLayoutApi::class)
@Composable
fun StreamVaultScreen(vm: MochiViewModel) {
    val videoPicker = rememberLauncherForActivityResult(ActivityResultContracts.OpenDocument()) { uri: Uri? ->
        if (uri != null) vm.loadMediaUri(uri)
    }
    val folderPicker = rememberLauncherForActivityResult(ActivityResultContracts.OpenDocumentTree()) { uri: Uri? ->
        if (uri != null) vm.linkVaultFolder(uri)
    }

    var previewCollapsed by remember { mutableStateOf(false) }
    var showSaveClip by remember { mutableStateOf(false) }
    var clipName by remember { mutableStateOf("") }

    if (showSaveClip) {
        AlertDialog(
            onDismissRequest = { showSaveClip = false },
            title = { Text("Save Clip to Offline Vault") },
            text = {
                OutlinedTextField(
                    value = clipName,
                    onValueChange = { clipName = it },
                    label = { Text("Clip Name") },
                    singleLine = true
                )
            },
            confirmButton = {
                Button(onClick = {
                    vm.saveActiveClipToVault(clipName)
                    clipName = ""
                    showSaveClip = false
                }) { Text("Save") }
            },
            dismissButton = {
                TextButton(onClick = { showSaveClip = false }) { Text("Cancel") }
            }
        )
    }

    val totalFrames = vm.activeClipFrameCount
    val idx = if (totalFrames == 0) 0 else vm.streamPreviewIndex.coerceIn(0, totalFrames - 1)
    val rev = vm.streamPreviewRev
    val previewBmp = remember(rev, vm.oledTint) {
        OledImageConverter.frameToPreviewBitmap(
            vm.activeStreamPreviewFrame,
            onColor = vm.oledTint.colorHex.toInt()
        ).asImageBitmap()
    }
    val sParams = vm.streamConvertParams

    Column(modifier = Modifier.fillMaxSize()) {
        // Pinned Sticky Video / GIF OLED Stage — stays fixed while tuning controls & vault scroll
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
                        text = if (vm.isStreaming) "UDP LIVE STREAM (PORT ${vm.status.udpPort})"
                        else "VIDEO / GIF • LIVE PINCH & DRAG",
                        color = if (vm.isStreaming) MochiGreen else MochiCyan,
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
                            contentDescription = "Toggle Video Preview",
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
                                if (vm.isStreaming) MochiGreen else if (vm.streamTrimFpsDirty) MochiAmber else MochiBorder,
                                RoundedCornerShape(12.dp)
                            )
                            .pointerInput(Unit) {
                                detectTransformGestures { _, pan, zoomChange, _ ->
                                    val dxNorm = pan.x / (size.width / 2f).coerceAtLeast(1f)
                                    val dyNorm = pan.y / (size.height / 2f).coerceAtLeast(1f)
                                    vm.updateStreamTransform { cur ->
                                        cur.copy(
                                            zoom = (cur.zoom * zoomChange).coerceIn(0.4f, 4.0f),
                                            panX = (cur.panX + dxNorm).coerceIn(-1.5f, 1.5f),
                                            panY = (cur.panY + dyNorm).coerceIn(-1.5f, 1.5f)
                                        )
                                    }
                                }
                            }
                    ) {
                        Image(
                            bitmap = previewBmp,
                            contentDescription = "Clip Preview",
                            modifier = Modifier.fillMaxSize(),
                            contentScale = ContentScale.FillBounds,
                            filterQuality = FilterQuality.None
                        )
                        val badgeText = when {
                            vm.streamTrimFpsDirty -> "FPS/Trim changed • Tap Apply FPS/Trim"
                            totalFrames == 0 -> "No clip loaded"
                            else -> "Frame ${idx + 1}/$totalFrames @ ${vm.clipFps} FPS"
                        }
                        Text(
                            text = badgeText,
                            color = if (vm.streamTrimFpsDirty) MochiAmber else MochiCyan,
                            fontSize = 11.sp,
                            modifier = Modifier
                                .align(Alignment.BottomStart)
                                .background(Color(0xAA04070D), RoundedCornerShape(6.dp))
                                .padding(horizontal = 6.dp, vertical = 2.dp)
                        )
                    }
                }

                if (vm.isExtracting) {
                    LinearProgressIndicator(
                        progress = { vm.extractProgress },
                        modifier = Modifier.fillMaxWidth()
                    )
                    Text("Decoding frames once...", color = MochiCyan, fontSize = 12.sp)
                }

                // Pinned quick toolbar
                Row(
                    modifier = Modifier.fillMaxWidth(),
                    horizontalArrangement = Arrangement.spacedBy(6.dp)
                ) {
                    Button(
                        onClick = { videoPicker.launch(arrayOf("video/*", "image/gif")) },
                        modifier = Modifier.weight(1f),
                        enabled = !vm.isExtracting,
                        contentPadding = PaddingValues(horizontal = 6.dp, vertical = 6.dp)
                    ) { Text("Pick", fontSize = 11.sp, maxLines = 1) }

                    Button(
                        onClick = {
                            if (vm.isStreaming) vm.stopStreaming() else vm.startStreamingClip()
                        },
                        modifier = Modifier.weight(1f),
                        enabled = totalFrames > 0 && !vm.isExtracting,
                        colors = ButtonDefaults.buttonColors(
                            containerColor = if (vm.isStreaming) MochiRed else MochiCyan
                        ),
                        contentPadding = PaddingValues(horizontal = 6.dp, vertical = 6.dp)
                    ) { Text(if (vm.isStreaming) "Stop" else "Stream", fontSize = 11.sp, maxLines = 1) }

                    Button(
                        onClick = { vm.updateStreamConfig(reextract = true) },
                        modifier = Modifier.weight(1f),
                        enabled = !vm.isExtracting && vm.hasLoadedMediaSource() && vm.streamTrimFpsDirty,
                        colors = ButtonDefaults.buttonColors(
                            containerColor = if (vm.streamTrimFpsDirty) MochiAmber else MochiCardAlt,
                            contentColor = if (vm.streamTrimFpsDirty) Color.Black else MochiMuted
                        ),
                        contentPadding = PaddingValues(horizontal = 6.dp, vertical = 6.dp)
                    ) { Text("Apply FPS", fontSize = 11.sp, maxLines = 1) }

                    OutlinedButton(
                        onClick = { showSaveClip = true },
                        enabled = totalFrames > 0,
                        contentPadding = PaddingValues(horizontal = 8.dp, vertical = 6.dp)
                    ) { Text("Save", fontSize = 11.sp, maxLines = 1) }
                }
            }
            HorizontalDivider(color = MochiBorder)
        }

        // Scrollable framing, FPS, trim & offline vault underneath
        LazyColumn(
            modifier = Modifier
                .fillMaxWidth()
                .weight(1f),
            contentPadding = PaddingValues(14.dp),
            verticalArrangement = Arrangement.spacedBy(12.dp)
        ) {
            item {
                MochiSectionCard(title = "Video Framing & Stream Tuning (Live — No Re-Encode)") {
                    Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
                        Text("Stream FPS: ${vm.clipFps} FPS", fontSize = 12.sp)
                        Slider(
                            value = vm.clipFps.toFloat(),
                            onValueChange = { vm.updateStreamConfig(fps = it.roundToInt()) },
                            valueRange = 4f..22f
                        )

                        Text(
                            "Trim Window: ${(vm.trimStart * 100).roundToInt()}% - ${(vm.trimEnd * 100).roundToInt()}%",
                            fontSize = 12.sp
                        )
                        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                            Slider(
                                value = vm.trimStart,
                                onValueChange = { vm.updateStreamConfig(tStart = it) },
                                valueRange = 0f..0.85f,
                                modifier = Modifier.weight(1f)
                            )
                            Slider(
                                value = vm.trimEnd,
                                onValueChange = { vm.updateStreamConfig(tEnd = it) },
                                valueRange = 0.1f..1f,
                                modifier = Modifier.weight(1f)
                            )
                        }

                        if (vm.hasTransformableSource()) {
                            StudioSlider("Video Zoom", sParams.zoom, 0.4f..4.0f, "${"%.2f".format(sParams.zoom)}x") { v ->
                                vm.updateStreamTransform { it.copy(zoom = v) }
                            }
                            StudioSlider("Video Pan X", sParams.panX, -1.5f..1.5f, "${(sParams.panX * 100).roundToInt()}%") { v ->
                                vm.updateStreamTransform { it.copy(panX = v) }
                            }
                            StudioSlider("Video Pan Y", sParams.panY, -1.5f..1.5f, "${(sParams.panY * 100).roundToInt()}%") { v ->
                                vm.updateStreamTransform { it.copy(panY = v) }
                            }

                            Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                                OutlinedButton(
                                    onClick = {
                                        vm.updateStreamTransform { it.copy(rotationDeg = (it.rotationDeg + 90f) % 360f) }
                                    },
                                    modifier = Modifier.weight(1f)
                                ) { Text("Rotate (${sParams.rotationDeg.roundToInt()}\u00B0)", fontSize = 12.sp) }
                                OutlinedButton(
                                    onClick = {
                                        vm.updateStreamTransform { it.copy(zoom = 1f, panX = 0f, panY = 0f, rotationDeg = 0f) }
                                    },
                                    modifier = Modifier.weight(1f)
                                ) { Text("Reset Crop", fontSize = 12.sp) }
                            }

                            Row(
                                modifier = Modifier.fillMaxWidth(),
                                horizontalArrangement = Arrangement.SpaceBetween,
                                verticalAlignment = Alignment.CenterVertically
                            ) {
                                Text("Fill 2:1 Frame", fontSize = 13.sp)
                                Switch(
                                    checked = sParams.fitCover,
                                    onCheckedChange = { c -> vm.updateStreamTransform { it.copy(fitCover = c) } }
                                )
                            }
                        }

                        Row(
                            modifier = Modifier.fillMaxWidth(),
                            horizontalArrangement = Arrangement.SpaceBetween,
                            verticalAlignment = Alignment.CenterVertically
                        ) {
                            Text("Loop Playback", fontSize = 13.sp)
                            Switch(checked = vm.streamLoop, onCheckedChange = { vm.updateStreamConfig(loop = it) })
                        }

                        Text("Live Dither Engine (Instant Switch)", color = MochiMuted, fontSize = 11.sp)
                        FlowRow(
                            horizontalArrangement = Arrangement.spacedBy(6.dp),
                            verticalArrangement = Arrangement.spacedBy(6.dp)
                        ) {
                            listOf(
                                OledAlgo.BAYER_4X4,
                                OledAlgo.ATKINSON,
                                OledAlgo.SOBEL_EDGE,
                                OledAlgo.OTSU_HARD
                            ).forEach { a ->
                                FilterChip(
                                    selected = vm.streamAlgo == a,
                                    onClick = { vm.updateStreamConfig(algo = a) },
                                    label = { Text(a.label, fontSize = 11.sp) }
                                )
                            }
                        }
                    }
                }
            }

            item {
                MochiSectionCard(title = "Vault Storage Folder (Reachable in Files App)") {
                    Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
                        Text(
                            text = if (vm.isCustomVaultLinked) {
                                "Folder: ${vm.vaultFolderLabel} (saves .mxbm/.mclip + .png)"
                            } else {
                                "Private App Storage — link a folder like Documents/QBitVault so your stickers survive reinstalls and show in Files."
                            },
                            color = if (vm.isCustomVaultLinked) MochiCyan else MochiMuted,
                            fontSize = 12.sp
                        )
                        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                            Button(
                                onClick = { folderPicker.launch(null) },
                                modifier = Modifier.weight(1f)
                            ) {
                                Text(if (vm.isCustomVaultLinked) "Change Folder" else "Choose Folder", fontSize = 12.sp)
                            }
                            if (vm.isCustomVaultLinked) {
                                OutlinedButton(onClick = { vm.unlinkVaultFolder() }) {
                                    Text("Reset", fontSize = 12.sp)
                                }
                            }
                        }
                    }
                }
            }

            item {
                Text(
                    text = "OFFLINE STICKER & CLIP VAULT (${vm.vaultItems.size})",
                    color = MochiMuted,
                    fontSize = 11.sp,
                    fontWeight = FontWeight.SemiBold,
                    modifier = Modifier.padding(horizontal = 4.dp)
                )
            }

            if (vm.vaultItems.isEmpty()) {
                item {
                    MochiSectionCard(title = "Vault Empty") {
                        Text(
                            "Save converted photos from OLED Studio or animated clips above to play them back anytime — even offline.",
                            color = MochiMuted,
                            fontSize = 12.sp
                        )
                    }
                }
            } else {
                items(vm.vaultItems, key = { it.id }) { item ->
                    val thumb = remember(item.id, vm.oledTint) {
                        OledImageConverter.frameToPreviewBitmap(
                            item.previewFrame,
                            onColor = vm.oledTint.colorHex.toInt()
                        ).asImageBitmap()
                    }
                    Card(
                        modifier = Modifier.fillMaxWidth(),
                        shape = RoundedCornerShape(14.dp),
                        colors = CardDefaults.cardColors(containerColor = MochiCard),
                        border = BorderStroke(1.dp, MochiBorder)
                    ) {
                        Row(
                            modifier = Modifier.padding(10.dp),
                            verticalAlignment = Alignment.CenterVertically,
                            horizontalArrangement = Arrangement.spacedBy(10.dp)
                        ) {
                            Image(
                                bitmap = thumb,
                                contentDescription = item.name,
                                modifier = Modifier
                                    .size(width = 88.dp, height = 44.dp)
                                    .clip(RoundedCornerShape(6.dp))
                                    .border(1.dp, MochiBorder, RoundedCornerShape(6.dp)),
                                contentScale = ContentScale.FillBounds,
                                filterQuality = FilterQuality.None
                            )
                            Column(modifier = Modifier.weight(1f)) {
                                Text(item.name, fontWeight = FontWeight.SemiBold, fontSize = 14.sp, maxLines = 1)
                                val sub = if (item.type == VaultItemType.STICKER) "Static 128x64 Sticker"
                                else "${item.frameCount} frames @ ${item.fps} FPS"
                                Text(sub, color = MochiMuted, fontSize = 11.sp)
                            }
                            Button(
                                onClick = { vm.openVaultItem(item) },
                                contentPadding = PaddingValues(horizontal = 10.dp, vertical = 6.dp)
                            ) {
                                Text(if (item.type == VaultItemType.STICKER) "Show" else "Play", fontSize = 12.sp)
                            }
                            OutlinedButton(
                                onClick = { vm.deleteVaultItem(item) },
                                contentPadding = PaddingValues(horizontal = 8.dp, vertical = 6.dp)
                            ) { Text("Del", fontSize = 11.sp) }
                        }
                    }
                }
            }
        }
    }
}
