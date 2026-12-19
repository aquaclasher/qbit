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

/**
 * Lightweight (~1.45s) pure-Canvas QBit hop-walk, curious look-around, blink & smile splash.
 * Zero bundled assets; tap anywhere to skip immediately.
 */
@Composable
fun QBitSplashOverlay(onFinished: () -> Unit) {
    val progress = remember { Animatable(0f) }
    val interactionSource = remember { MutableInteractionSource() }

    LaunchedEffect(Unit) {
        progress.animateTo(
            targetValue = 1f,
            animationSpec = tween(durationMillis = 1450, easing = FastOutSlowInEasing)
        )
        delay(50L)
        onFinished()
    }

    val p = progress.value
    val fadeOut = if (p > 0.84f) ((1f - p) / 0.16f).coerceIn(0f, 1f) else 1f
    val scaleOut = if (p > 0.84f) 1f + ((p - 0.84f) / 0.16f) * 0.12f else 1f
    val titleAlpha = when {
        p < 0.58f -> 0f
        p < 0.72f -> (p - 0.58f) / 0.14f
        else -> 1f
    }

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

            // Phase 1 (0.00 -> 0.36): Hop-walk entrance + squash-and-stretch settle
            val rise = (p / 0.36f).coerceIn(0f, 1f)
            val easeRise = 1f - (1f - rise) * (1f - rise) * (1f - rise)
            val hop = if (p < 0.36f) -abs(sin(rise * Math.PI * 2.5)).toFloat() * 22.dp.toPx() else 0f
            val headY = cy + (1f - easeRise) * 145.dp.toPx() + hop

            val squash = when {
                p in 0.34f..0.41f -> sin(((p - 0.34f) / 0.07f) * Math.PI).toFloat()
                else -> 0f
            }
            val visorW = 172.dp.toPx() * (1f + squash * 0.07f)
            val visorH = 106.dp.toPx() * (1f - squash * 0.09f)
            val visorLeft = cx - visorW / 2f
            val visorTop = headY - visorH / 2f

            // Ground shadow
            val shadowScale = (0.45f + easeRise * 0.55f) * (1f + squash * 0.12f)
            drawOval(
                color = MochiCyan.copy(alpha = 0.14f * easeRise),
                topLeft = Offset(cx - 64.dp.toPx() * shadowScale, cy + 62.dp.toPx()),
                size = Size(128.dp.toPx() * shadowScale, 16.dp.toPx())
            )

            // Cute bobbing little feet while hopping up
            if (p < 0.52f) {
                val stride = if (p < 0.36f) sin(rise * Math.PI * 5.0).toFloat() * 6.dp.toPx() else 0f
                drawRoundRect(
                    color = MochiViolet.copy(alpha = 0.9f),
                    topLeft = Offset(cx - 38.dp.toPx(), visorTop + visorH + 3.dp.toPx() + stride),
                    size = Size(24.dp.toPx(), 10.dp.toPx()),
                    cornerRadius = CornerRadius(5.dp.toPx())
                )
                drawRoundRect(
                    color = MochiViolet.copy(alpha = 0.9f),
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
                color = MochiCyan.copy(alpha = 0.6f),
                topLeft = Offset(visorLeft, visorTop),
                size = Size(visorW, visorH),
                cornerRadius = CornerRadius(24.dp.toPx(), 24.dp.toPx()),
                style = Stroke(width = 2.dp.toPx())
            )

            // Phase 2 (0.36 -> 0.56): Curious look left -> right dart
            val lookX = when {
                p in 0.38f..0.46f -> -10.dp.toPx()
                p in 0.46f..0.54f -> 10.dp.toPx()
                else -> 0f
            }
            // Phase 3 (0.56 -> 0.84): Blink -> joyful ^_^ smile + sparkles
            val blinkScale = if (p in 0.55f..0.60f) 0.12f else 1f
            val happySmile = p >= 0.61f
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

                // Little celebration sparkles
                val sp = ((p - 0.61f) / 0.23f).coerceIn(0f, 1f)
                val spAlpha = (1f - sp * 0.5f)
                listOf(
                    Offset(visorLeft - 14.dp.toPx(), visorTop + 14.dp.toPx() - sp * 10.dp.toPx()),
                    Offset(visorLeft + visorW + 14.dp.toPx(), visorTop + 18.dp.toPx() - sp * 12.dp.toPx()),
                    Offset(visorLeft + visorW + 8.dp.toPx(), visorTop + visorH - 6.dp.toPx() - sp * 8.dp.toPx())
                ).forEach { pt ->
                    drawCircle(MochiCyan.copy(alpha = spAlpha), radius = 4.dp.toPx(), center = pt)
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
        )
    }
}
