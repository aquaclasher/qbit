package com.mochi.companion.ui

import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.aspectRatio
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableLongStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.geometry.CornerRadius
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.StrokeCap
import androidx.compose.ui.graphics.drawscope.DrawScope
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.graphics.nativeCanvas
import androidx.compose.ui.unit.dp
import com.mochi.companion.data.MochiStatus
import com.mochi.companion.data.OledTint
import kotlinx.coroutines.delay
import kotlin.math.PI
import kotlin.math.cos
import kotlin.math.sin

/**
 * Pure Compose 128x64 SH1106 live face simulator driven solely by already-synced status & gaze.
 * Zero extra ESP32 traffic.
 */
@Composable
fun LiveOledFacePreview(
    status: MochiStatus,
    tint: OledTint,
    gazeX: Float,
    gazeY: Float,
    modifier: Modifier = Modifier
) {
    var tickMs by remember { mutableLongStateOf(0L) }
    LaunchedEffect(Unit) {
        val t0 = System.currentTimeMillis()
        while (true) {
            tickMs = System.currentTimeMillis() - t0
            delay(50L)
        }
    }

    val fg = Color(tint.colorHex)
    val bg = Color(0xFF04070D)

    Box(
        modifier = modifier
            .fillMaxWidth()
            .padding(horizontal = 14.dp, vertical = 6.dp)
            .aspectRatio(2f)
            .clip(RoundedCornerShape(12.dp))
            .background(bg)
            .border(1.5.dp, fg.copy(alpha = 0.45f), RoundedCornerShape(12.dp))
    ) {
        Canvas(modifier = Modifier.fillMaxSize()) {
            val sx = size.width / 128f
            val sy = size.height / 64f
            fun fx(x: Float) = x * sx
            fun fy(y: Float) = y * sy

            val blinkCycle = tickMs % 3600L
            val blinkScale = if (blinkCycle in 0L..120L) 0.12f else 1f
            val bobY = sin(tickMs / 380.0).toFloat() * 1.6f
            val gx = gazeX.coerceIn(-1f, 1f) * 9f
            val gy = gazeY.coerceIn(-1f, 1f) * 5f

            val isPomo = status.pomodoroActive && !status.karaoke
            val isKaraoke = status.karaoke

            if (isPomo) {
                val rem = status.pomodoroSec.coerceAtLeast(0L)
                val lVal = if (rem >= 3600L) rem / 3600L else rem / 60L
                val rVal = if (rem >= 3600L) (rem % 3600L) / 60L else rem % 60L
                val lTxt = "%02d".format(lVal.coerceAtMost(99L))
                val rTxt = "%02d".format(rVal)
                val eH = (42f * blinkScale).coerceAtLeast(3f)
                listOf(34f, 94f).forEachIndexed { i, cx ->
                    drawRoundRect(
                        color = fg,
                        topLeft = Offset(fx(cx - 21f), fy(27f - eH / 2f + bobY * 0.5f)),
                        size = Size(fx(42f), fy(eH)),
                        cornerRadius = CornerRadius(fx(9f), fy(9f))
                    )
                    if (eH >= 24f) {
                        val paint = android.graphics.Paint().apply {
                            color = android.graphics.Color.rgb(4, 7, 13)
                            textSize = fy(22f)
                            textAlign = android.graphics.Paint.Align.CENTER
                            isFakeBoldText = true
                            isAntiAlias = true
                        }
                        drawContext.canvas.nativeCanvas.drawText(
                            if (i == 0) lTxt else rTxt,
                            fx(cx),
                            fy(35f + bobY * 0.5f),
                            paint
                        )
                    }
                }
                if (((tickMs / 500L) and 1L) == 0L) {
                    drawRect(fg, Offset(fx(62.5f), fy(21f)), Size(fx(3f), fy(3f)))
                    drawRect(fg, Offset(fx(62.5f), fy(31f)), Size(fx(3f), fy(3f)))
                }
                drawLine(fg.copy(alpha = 0.5f), Offset(fx(4f), fy(61f)), Offset(fx(124f), fy(61f)), fy(1.2f))
                return@Canvas
            }

            if (isKaraoke) {
                val bop = -kotlin.math.abs(sin(tickMs / 170.0).toFloat()) * 4f
                val sway = sin(tickMs / 340.0).toFloat() * 3f
                drawHappyArc(fx(36f + sway), fy(28f + bop), fx(13f), fy(11f), fg, sx)
                drawHappyArc(fx(92f + sway), fy(28f + bop), fx(13f), fy(11f), fg, sx)
                // Singing mouth
                val open = (((tickMs / 160L) % 3L) != 2L)
                if (open) {
                    drawOval(fg, Offset(fx(57f + sway), fy(47f + bop * 0.5f)), Size(fx(14f), fy(9f)))
                    drawOval(bg, Offset(fx(60f + sway), fy(49f + bop * 0.5f)), Size(fx(8f), fy(5f)))
                } else {
                    drawRoundRect(fg, Offset(fx(58f + sway), fy(50f)), Size(fx(12f), fy(3f)), CornerRadius(fx(2f)))
                }
                // Mic at bottom-right
                val mb = if (((tickMs / 160L) and 1L) == 0L) -2f else 0f
                drawLine(fg, Offset(fx(98f), fy(50f + mb)), Offset(fx(106f), fy(62f + mb)), fx(3f), StrokeCap.Round)
                drawCircle(fg, fx(5.5f), Offset(fx(96f), fy(46f + mb)))
                // Floating music notes
                val np = (tickMs % 1600L) / 1600f
                drawCircle(fg, fx(2.3f), Offset(fx(12f), fy(52f - np * 36f)))
                drawLine(fg, Offset(fx(14f), fy(52f - np * 36f)), Offset(fx(14f), fy(44f - np * 36f)), fx(1.4f))
                drawCircle(fg, fx(2.3f), Offset(fx(114f), fy(44f - ((np + 0.5f) % 1f) * 32f)))
                drawLine(fg, Offset(fx(116f), fy(44f - ((np + 0.5f) % 1f) * 32f)), Offset(fx(116f), fy(36f - ((np + 0.5f) % 1f) * 32f)), fx(1.4f))
                return@Canvas
            }

            val emo = status.emotion
            val lcx = 38f + gx
            val rcx = 90f + gx
            val ey = 28f + gy + bobY

            when (emo) {
                1, 12 -> { // Happy / Eating
                    drawHappyArc(fx(lcx), fy(ey), fx(13f), fy(10f), fg, sx)
                    drawHappyArc(fx(rcx), fy(ey), fx(13f), fy(10f), fg, sx)
                }
                4 -> { // Love hearts
                    val pulse = 1f + sin(tickMs / 150.0).toFloat() * 0.08f
                    drawHeart(fx(lcx), fy(ey), fx(13f * pulse), fg)
                    drawHeart(fx(rcx), fy(ey), fx(13f * pulse), fg)
                }
                6 -> { // Dizzy spirals
                    drawSpiral(fx(lcx), fy(ey), fx(12f), (tickMs / 100f), fg, sx)
                    drawSpiral(fx(rcx), fy(ey), fx(12f), -(tickMs / 100f), fg, sx)
                }
                9 -> { // Wink
                    drawEyeBox(lcx, ey, 26f, 34f * blinkScale, 11f, fg, bg, sx, sy, true)
                    drawHappyArc(fx(rcx), fy(ey - 2f), fx(14f), fy(10f), fg, sx)
                }
                else -> {
                    val hBase = when (emo) {
                        5 -> 40f
                        7 -> 11f
                        3 -> 16f
                        else -> 34f
                    }
                    val eH = (hBase * blinkScale).coerceAtLeast(3f)
                    drawEyeBox(lcx, ey, 26f, eH, 10f, fg, bg, sx, sy, emo in listOf(0, 8, 10, 11))
                    drawEyeBox(rcx, ey, 26f, eH, 10f, fg, bg, sx, sy, emo in listOf(0, 8, 10, 11))
                    if (emo == 2) { // Angry inward brow mask
                        val lp = Path().apply {
                            moveTo(fx(lcx - 14f), fy(ey - eH / 2f - 1f))
                            lineTo(fx(lcx + 14f), fy(ey - eH / 2f - 1f))
                            lineTo(fx(lcx + 14f), fy(ey - eH / 2f + 12f))
                            close()
                        }
                        val rp = Path().apply {
                            moveTo(fx(rcx - 14f), fy(ey - eH / 2f - 1f))
                            lineTo(fx(rcx + 14f), fy(ey - eH / 2f - 1f))
                            lineTo(fx(rcx - 14f), fy(ey - eH / 2f + 12f))
                            close()
                        }
                        drawPath(lp, bg)
                        drawPath(rp, bg)
                    }
                    if (emo == 8) { // Tears
                        val dy = ((tickMs % 800L) / 800f) * 14f
                        drawCircle(fg, fx(2.3f), Offset(fx(lcx), fy(ey + eH / 2f + 3f + dy)))
                        drawCircle(fg, fx(2.3f), Offset(fx(rcx), fy(ey + eH / 2f + 3f + ((dy + 7f) % 14f))))
                    }
                }
            }

            // Simple expressive mouth
            val mY = 52f + gy * 0.4f
            val mX = 64f + gx * 0.4f
            when (emo) {
                1, 4 -> {
                    val mp = Path().apply {
                        moveTo(fx(mX - 9f), fy(mY - 2f))
                        quadraticTo(fx(mX), fy(mY + 7f), fx(mX + 9f), fy(mY - 2f))
                    }
                    drawPath(mp, fg, style = Stroke(width = fx(2.6f), cap = StrokeCap.Round))
                }
                5, 11 -> {
                    drawCircle(fg, fx(4.5f), Offset(fx(mX), fy(mY)))
                    drawCircle(bg, fx(2.5f), Offset(fx(mX), fy(mY)))
                }
                else -> {
                    drawRoundRect(
                        fg,
                        Offset(fx(mX - 8f), fy(mY - 1.5f)),
                        Size(fx(16f), fy(3.2f)),
                        CornerRadius(fx(1.6f))
                    )
                }
            }
        }
    }
}

private fun DrawScope.drawEyeBox(
    cx: Float,
    cy: Float,
    w: Float,
    h: Float,
    r: Float,
    fg: Color,
    bg: Color,
    sx: Float,
    sy: Float,
    catchlight: Boolean
) {
    drawRoundRect(
        color = fg,
        topLeft = Offset((cx - w / 2f) * sx, (cy - h / 2f) * sy),
        size = Size(w * sx, h * sy),
        cornerRadius = CornerRadius(r * sx, r * sy)
    )
    if (catchlight && h >= 16f) {
        drawRect(bg, Offset((cx - w / 2f + 5f) * sx, (cy - h / 2f + 5f) * sy), Size(3.2f * sx, 3.2f * sy))
    }
}

private fun DrawScope.drawHappyArc(cx: Float, cy: Float, rx: Float, ry: Float, fg: Color, sx: Float) {
    val path = Path().apply {
        moveTo(cx - rx, cy + ry * 0.35f)
        quadraticTo(cx, cy - ry, cx + rx, cy + ry * 0.35f)
    }
    drawPath(path, fg, style = Stroke(width = 4.6f * sx, cap = StrokeCap.Round))
}

private fun DrawScope.drawHeart(cx: Float, cy: Float, r: Float, fg: Color) {
    val p = Path().apply {
        moveTo(cx, cy + r * 0.8f)
        cubicTo(cx - r * 1.3f, cy, cx - r * 0.9f, cy - r * 1.1f, cx, cy - r * 0.35f)
        cubicTo(cx + r * 0.9f, cy - r * 1.1f, cx + r * 1.3f, cy, cx, cy + r * 0.8f)
        close()
    }
    drawPath(p, fg)
}

private fun DrawScope.drawSpiral(cx: Float, cy: Float, maxR: Float, phase: Float, fg: Color, sx: Float) {
    val path = Path()
    for (i in 0..22) {
        val t = i / 22f
        val ang = phase + t * 3.5f * PI.toFloat()
        val rr = maxR * t
        val px = cx + cos(ang) * rr
        val py = cy + sin(ang) * rr
        if (i == 0) path.moveTo(px, py) else path.lineTo(px, py)
    }
    drawPath(path, fg, style = Stroke(width = 2.4f * sx, cap = StrokeCap.Round))
}
