package com.mochi.companion.ui

import androidx.compose.animation.core.Animatable
import androidx.compose.animation.core.FastOutSlowInEasing
import androidx.compose.animation.core.tween
import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.clickable
import androidx.compose.foundation.interaction.MutableInteractionSource
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.remember
import androidx.compose.ui.Modifier
import androidx.compose.ui.geometry.CornerRadius
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.StrokeCap
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.graphics.graphicsLayer
import androidx.compose.ui.unit.dp
import kotlinx.coroutines.delay

/**
 * Lightweight (~0.95s) pure-Canvas QBit wake-up animation played on cold launch.
 * Zero bundled image/Lottie assets; tap anywhere to skip immediately.
 */
@Composable
fun QBitSplashOverlay(onFinished: () -> Unit) {
    val progress = remember { Animatable(0f) }
    val interactionSource = remember { MutableInteractionSource() }

    LaunchedEffect(Unit) {
        progress.animateTo(
            targetValue = 1f,
            animationSpec = tween(durationMillis = 950, easing = FastOutSlowInEasing)
        )
        delay(60L)
        onFinished()
    }

    val p = progress.value
    val fadeOut = if (p > 0.78f) ((1f - p) / 0.22f).coerceIn(0f, 1f) else 1f
    val scaleOut = if (p > 0.78f) 1f + ((p - 0.78f) / 0.22f) * 0.14f else 1f

    Box(
        modifier = Modifier
            .fillMaxSize()
            .graphicsLayer {
                alpha = fadeOut
                scaleX = scaleOut
                scaleY = scaleOut
            }
            .background(MochiBg)
            .clickable(
                interactionSource = interactionSource,
                indication = null,
                onClick = onFinished
            )
    ) {
        Canvas(modifier = Modifier.fillMaxSize()) {
            val cx = size.width / 2f
            val cy = size.height / 2f

            // Hop/walk-up trajectory (0.0 -> 0.42)
            val rise = (p / 0.42f).coerceIn(0f, 1f)
            val easeRise = 1f - (1f - rise) * (1f - rise) * (1f - rise)
            val hopOffset = if (p < 0.42f) {
                -kotlin.math.abs(kotlin.math.sin(rise * Math.PI * 2.0)).toFloat() * 18.dp.toPx()
            } else {
                0f
            }
            val headY = cy + (1f - easeRise) * 140.dp.toPx() + hopOffset

            val visorW = 168.dp.toPx()
            val visorH = 104.dp.toPx()
            val visorLeft = cx - visorW / 2f
            val visorTop = headY - visorH / 2f

            // Subtle body shadow glow
            drawRoundRect(
                color = MochiCyan.copy(alpha = 0.12f * easeRise),
                topLeft = Offset(visorLeft - 10.dp.toPx(), visorTop - 10.dp.toPx()),
                size = Size(visorW + 20.dp.toPx(), visorH + 20.dp.toPx()),
                cornerRadius = CornerRadius(32.dp.toPx(), 32.dp.toPx())
            )

            // OLED Visor bezel
            drawRoundRect(
                color = Color(0xFF060910),
                topLeft = Offset(visorLeft, visorTop),
                size = Size(visorW, visorH),
                cornerRadius = CornerRadius(24.dp.toPx(), 24.dp.toPx())
            )
            drawRoundRect(
                color = MochiCyan.copy(alpha = 0.55f),
                topLeft = Offset(visorLeft, visorTop),
                size = Size(visorW, visorH),
                cornerRadius = CornerRadius(24.dp.toPx(), 24.dp.toPx()),
                style = Stroke(width = 2.dp.toPx())
            )

            // Blinking eyes -> happy smile curve (0.50 -> 0.78)
            val blinkPhase = when {
                p in 0.46f..0.54f -> 0.12f
                else -> 1f
            }
            val happySmile = p >= 0.56f
            val eyeW = 30.dp.toPx()
            val eyeH = (38.dp.toPx() * blinkPhase).coerceAtLeast(4.dp.toPx())
            val eyeGap = 32.dp.toPx()
            val leftEyeX = cx - eyeGap
            val rightEyeX = cx + eyeGap
            val eyeCy = headY - 6.dp.toPx()

            if (happySmile) {
                val stroke = Stroke(width = 7.dp.toPx(), cap = StrokeCap.Round)
                val arcW = 16.dp.toPx()
                val arcH = 12.dp.toPx()
                listOf(leftEyeX, rightEyeX).forEach { ex ->
                    val path = Path().apply {
                        moveTo(ex - arcW, eyeCy + 4.dp.toPx())
                        quadraticTo(ex, eyeCy - arcH, ex + arcW, eyeCy + 4.dp.toPx())
                    }
                    drawPath(path, color = MochiCyan, style = stroke)
                }
                // Happy smile mouth
                val mPath = Path().apply {
                    moveTo(cx - 14.dp.toPx(), headY + 22.dp.toPx())
                    quadraticTo(cx, headY + 34.dp.toPx(), cx + 14.dp.toPx(), headY + 22.dp.toPx())
                }
                drawPath(mPath, color = MochiViolet, style = Stroke(width = 5.dp.toPx(), cap = StrokeCap.Round))
            } else {
                listOf(leftEyeX, rightEyeX).forEach { ex ->
                    drawRoundRect(
                        color = MochiCyan,
                        topLeft = Offset(ex - eyeW / 2f, eyeCy - eyeH / 2f),
                        size = Size(eyeW, eyeH),
                        cornerRadius = CornerRadius(12.dp.toPx(), 12.dp.toPx())
                    )
                    if (blinkPhase > 0.5f) {
                        drawCircle(
                            color = Color(0xFF060910),
                            radius = 3.dp.toPx(),
                            center = Offset(ex - 6.dp.toPx(), eyeCy - 9.dp.toPx())
                        )
                    }
                }
                drawRoundRect(
                    color = MochiViolet,
                    topLeft = Offset(cx - 12.dp.toPx(), headY + 22.dp.toPx()),
                    size = Size(24.dp.toPx(), 5.dp.toPx()),
                    cornerRadius = CornerRadius(3.dp.toPx(), 3.dp.toPx())
                )
            }
        }
    }
}
