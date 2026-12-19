package com.mochi.companion.ui

import androidx.compose.animation.core.Animatable
import androidx.compose.animation.core.LinearEasing
import androidx.compose.animation.core.tween
import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.clickable
import androidx.compose.foundation.interaction.MutableInteractionSource
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.padding
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.remember
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.geometry.CornerRadius
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.StrokeCap
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.graphics.graphicsLayer
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import kotlinx.coroutines.delay
import kotlin.math.abs
import kotlin.math.sin

private fun smoothStep(t: Float): Float {
    val c = t.coerceIn(0f, 1f)
    return c * c * (3f - 2f * c)
}

/**
 * Smoothly paced (~2.6s) pure-Canvas QBit hop-walk, curious look-around, blink & smile splash.
 * Uses LinearEasing on the master clock so every beat breathes cleanly; tap anywhere to skip.
 */
@Composable
fun QBitSplashOverlay(onFinished: () -> Unit) {
    val progress = remember { Animatable(0f) }
    val interactionSource = remember { MutableInteractionSource() }

    LaunchedEffect(Unit) {
        progress.animateTo(
            targetValue = 1f,
            animationSpec = tween(durationMillis = 2600, easing = LinearEasing)
        )
        delay(80L)
        onFinished()
    }

    val p = progress.value
    val fadeOut = if (p > 0.87f) ((1f - p) / 0.13f).coerceIn(0f, 1f) else 1f
    val scaleOut = if (p > 0.87f) 1f + smoothStep((p - 0.87f) / 0.13f) * 0.10f else 1f
    val titleProgress = ((p - 0.64f) / 0.12f).coerceIn(0f, 1f)
    val titleAlpha = smoothStep(titleProgress)
    val titleSlidePx = (1f - smoothStep(titleProgress)) * 12f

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
            ),
        contentAlignment = Alignment.Center
    ) {
        Canvas(modifier = Modifier.fillMaxSize()) {
            val cx = size.width / 2f
            val cy = size.height / 2f - 12.dp.toPx()

            // Phase 1 (0.00 -> 0.30): Hop-walk entrance (3 gentle bounces)
            val rise = (p / 0.30f).coerceIn(0f, 1f)
            val easeRise = 1f - (1f - rise) * (1f - rise) * (1f - rise)
            val hop = if (p < 0.30f) -abs(sin(rise * Math.PI * 3.0)).toFloat() * 20.dp.toPx() else 0f
            val headY = cy + (1f - easeRise) * 145.dp.toPx() + hop

            // Phase 2 (0.29 -> 0.38): Smooth landing squash-and-stretch settle
            val squash = if (p in 0.29f..0.38f) {
                sin(((p - 0.29f) / 0.09f) * Math.PI).toFloat()
            } else {
                0f
            }
            val visorW = 172.dp.toPx() * (1f + squash * 0.075f)
            val visorH = 106.dp.toPx() * (1f - squash * 0.095f)
            val visorLeft = cx - visorW / 2f
            val visorTop = headY - visorH / 2f

            // Ground shadow
            val shadowScale = (0.45f + easeRise * 0.55f) * (1f + squash * 0.12f)
            drawOval(
                color = MochiCyan.copy(alpha = 0.15f * easeRise),
                topLeft = Offset(cx - 64.dp.toPx() * shadowScale, cy + 62.dp.toPx()),
                size = Size(128.dp.toPx() * shadowScale, 16.dp.toPx())
            )

            // Cute bobbing little feet while hopping in
            if (p < 0.44f) {
                val stride = if (p < 0.30f) sin(rise * Math.PI * 6.0).toFloat() * 6.5.dp.toPx() else 0f
                val footAlpha = if (p > 0.38f) ((0.44f - p) / 0.06f).coerceIn(0f, 1f) else 1f
                drawRoundRect(
                    color = MochiViolet.copy(alpha = 0.9f * footAlpha),
                    topLeft = Offset(cx - 38.dp.toPx(), visorTop + visorH + 3.dp.toPx() + stride),
                    size = Size(24.dp.toPx(), 10.dp.toPx()),
                    cornerRadius = CornerRadius(5.dp.toPx())
                )
                drawRoundRect(
                    color = MochiViolet.copy(alpha = 0.9f * footAlpha),
                    topLeft = Offset(cx + 14.dp.toPx(), visorTop + visorH + 3.dp.toPx() - stride),
                    size = Size(24.dp.toPx(), 10.dp.toPx()),
                    cornerRadius = CornerRadius(5.dp.toPx())
                )
            }

            // Soft visor glow + OLED bezel
            drawRoundRect(
                color = MochiCyan.copy(alpha = 0.12f * easeRise),
                topLeft = Offset(visorLeft - 10.dp.toPx(), visorTop - 10.dp.toPx()),
                size = Size(visorW + 20.dp.toPx(), visorH + 20.dp.toPx()),
                cornerRadius = CornerRadius(32.dp.toPx(), 32.dp.toPx())
            )
            drawRoundRect(
                color = Color(0xFF060910),
                topLeft = Offset(visorLeft, visorTop),
                size = Size(visorW, visorH),
                cornerRadius = CornerRadius(24.dp.toPx(), 24.dp.toPx())
            )
            drawRoundRect(
                color = MochiCyan.copy(alpha = 0.62f),
                topLeft = Offset(visorLeft, visorTop),
                size = Size(visorW, visorH),
                cornerRadius = CornerRadius(24.dp.toPx(), 24.dp.toPx()),
                style = Stroke(width = 2.dp.toPx())
            )

            // Phase 3 (0.38 -> 0.57): Smoothly eased curious gaze left -> hold -> right -> center
            val maxLook = 11.dp.toPx()
            val lookX = when {
                p < 0.38f -> 0f
                p < 0.43f -> -maxLook * smoothStep((p - 0.38f) / 0.05f)
                p < 0.46f -> -maxLook
                p < 0.51f -> -maxLook + (2f * maxLook) * smoothStep((p - 0.46f) / 0.05f)
                p < 0.535f -> maxLook
                p < 0.57f -> maxLook * (1f - smoothStep((p - 0.535f) / 0.035f))
                else -> 0f
            }

            // Phase 4 (0.57 -> 0.64): Smooth sinusoidal blink
            val blinkScale = if (p in 0.57f..0.64f) {
                1f - 0.88f * sin(((p - 0.57f) / 0.07f) * Math.PI).toFloat()
            } else {
                1f
            }

            // Phase 5 (0.64 -> 0.87): Happy ^_^ smile + 4 rising sparkles + title held cleanly
            val happySmile = p >= 0.64f
            val eyeW = 31.dp.toPx()
            val eyeH = (39.dp.toPx() * blinkScale).coerceAtLeast(4.dp.toPx())
            val eyeGap = 33.dp.toPx()
            val leftEyeX = cx - eyeGap + lookX
            val rightEyeX = cx + eyeGap + lookX
            val eyeCy = headY - 6.dp.toPx()

            if (happySmile) {
                val stroke = Stroke(width = 7.dp.toPx(), cap = StrokeCap.Round)
                val arcW = 16.dp.toPx()
                val arcH = 12.dp.toPx()
                listOf(cx - eyeGap, cx + eyeGap).forEach { ex ->
                    val path = Path().apply {
                        moveTo(ex - arcW, eyeCy + 4.dp.toPx())
                        quadraticTo(ex, eyeCy - arcH, ex + arcW, eyeCy + 4.dp.toPx())
                    }
                    drawPath(path, color = MochiCyan, style = stroke)
                }
                val mPath = Path().apply {
                    moveTo(cx - 15.dp.toPx(), headY + 22.dp.toPx())
                    quadraticTo(cx, headY + 35.dp.toPx(), cx + 15.dp.toPx(), headY + 22.dp.toPx())
                }
                drawPath(mPath, color = MochiViolet, style = Stroke(width = 5.dp.toPx(), cap = StrokeCap.Round))

                // 4 rising celebration sparkles (cyan + violet)
                val sp = ((p - 0.64f) / 0.23f).coerceIn(0f, 1f)
                val spAlpha = (1f - sp * 0.45f)
                val sparkles = listOf(
                    Triple(Offset(visorLeft - 14.dp.toPx(), visorTop + 14.dp.toPx() - sp * 14.dp.toPx()), 4.5.dp.toPx(), MochiCyan),
                    Triple(Offset(visorLeft + visorW + 14.dp.toPx(), visorTop + 18.dp.toPx() - sp * 16.dp.toPx()), 4.2.dp.toPx(), MochiViolet),
                    Triple(Offset(visorLeft + visorW + 8.dp.toPx(), visorTop + visorH - 6.dp.toPx() - sp * 12.dp.toPx()), 3.6.dp.toPx(), MochiCyan),
                    Triple(Offset(visorLeft - 8.dp.toPx(), visorTop + visorH - 10.dp.toPx() - sp * 10.dp.toPx()), 3.4.dp.toPx(), MochiViolet)
                )
                sparkles.forEach { (pt, r, color) ->
                    drawCircle(color.copy(alpha = spAlpha), radius = r, center = pt)
                }
            } else {
                listOf(leftEyeX, rightEyeX).forEach { ex ->
                    drawRoundRect(
                        color = MochiCyan,
                        topLeft = Offset(ex - eyeW / 2f, eyeCy - eyeH / 2f),
                        size = Size(eyeW, eyeH),
                        cornerRadius = CornerRadius(12.dp.toPx(), 12.dp.toPx())
                    )
                    if (blinkScale > 0.5f) {
                        drawCircle(
                            color = Color(0xFF060910),
                            radius = 3.2.dp.toPx(),
                            center = Offset(ex - 6.dp.toPx(), eyeCy - 9.dp.toPx())
                        )
                    }
                }
                drawRoundRect(
                    color = MochiViolet,
                    topLeft = Offset(cx - 12.dp.toPx() + lookX * 0.35f, headY + 22.dp.toPx()),
                    size = Size(24.dp.toPx(), 5.dp.toPx()),
                    cornerRadius = CornerRadius(3.dp.toPx(), 3.dp.toPx())
                )
            }
        }

        Text(
            text = "QBit",
            color = MochiText.copy(alpha = titleAlpha),
            fontSize = 26.sp,
            fontWeight = FontWeight.Bold,
            letterSpacing = 1.5.sp,
            modifier = Modifier
                .align(Alignment.Center)
                .padding(top = 190.dp)
                .graphicsLayer {
                    translationY = titleSlidePx.dp.toPx()
                }
        )
    }
}
