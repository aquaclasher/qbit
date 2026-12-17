package com.mochi.companion.imaging

import android.graphics.Bitmap
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Matrix
import android.graphics.Paint
import kotlin.math.max
import kotlin.math.min
import kotlin.math.pow
import kotlin.math.roundToInt
import kotlin.math.sqrt

enum class OledAlgo(val label: String, val hint: String) {
    ATKINSON("Atkinson", "Cleanest for portraits & stickers"),
    FLOYD_STEINBERG("Floyd-Steinberg", "Detailed natural photos"),
    BAYER_4X4("Bayer 4x4", "Crisp retro grid & video"),
    BAYER_8X8("Bayer 8x8", "Smooth halftone shading"),
    ADAPTIVE_LOCAL("Manga / Local", "Text, sketches & uneven light"),
    SOBEL_EDGE("Neon Outline", "Glowing white-on-black lines"),
    OTSU_HARD("Auto Logo", "High-contrast icons & cutouts")
}

enum class ImagePreset(val label: String) {
    PORTRAIT("Portrait"),
    ANIME("Anime / Sticker"),
    NEON_LINE("Neon Outline"),
    MANGA("Manga / Text"),
    RETRO("Retro Halftone")
}

data class ConvertParams(
    val algo: OledAlgo = OledAlgo.ATKINSON,
    val fitCover: Boolean = true,
    val zoom: Float = 1.0f,
    val panX: Float = 0.0f,
    val panY: Float = 0.0f,
    val rotationDeg: Float = 0.0f,
    val brightness: Float = 0.0f,     // -80..+80
    val contrast: Float = 1.15f,      // 0.4..2.4
    val gamma: Float = 1.0f,          // 0.5..2.0
    val sharpen: Float = 0.45f,       // 0.0..1.5
    val localContrast: Float = 0.35f, // 0.0..1.0
    val thresholdOffset: Float = 0f,  // -60..+60
    val despeckle: Boolean = true,
    val thicken: Boolean = false,
    val invert: Boolean = false
) {
    companion object {
        fun fromPreset(preset: ImagePreset, currentTransform: ConvertParams = ConvertParams()): ConvertParams {
            val base = currentTransform.copy(
                brightness = 0f,
                thresholdOffset = 0f,
                invert = false,
                thicken = false
            )
            return when (preset) {
                ImagePreset.PORTRAIT -> base.copy(
                    algo = OledAlgo.ATKINSON,
                    contrast = 1.18f,
                    gamma = 1.05f,
                    sharpen = 0.55f,
                    localContrast = 0.45f,
                    despeckle = true
                )
                ImagePreset.ANIME -> base.copy(
                    algo = OledAlgo.ATKINSON,
                    contrast = 1.35f,
                    gamma = 0.95f,
                    sharpen = 0.70f,
                    localContrast = 0.25f,
                    despeckle = true
                )
                ImagePreset.NEON_LINE -> base.copy(
                    algo = OledAlgo.SOBEL_EDGE,
                    contrast = 1.25f,
                    gamma = 1.0f,
                    sharpen = 0.45f,
                    localContrast = 0.20f,
                    thresholdOffset = -8f,
                    despeckle = true
                )
                ImagePreset.MANGA -> base.copy(
                    algo = OledAlgo.ADAPTIVE_LOCAL,
                    contrast = 1.20f,
                    gamma = 1.0f,
                    sharpen = 0.65f,
                    localContrast = 0.15f,
                    despeckle = true
                )
                ImagePreset.RETRO -> base.copy(
                    algo = OledAlgo.BAYER_4X4,
                    contrast = 1.20f,
                    gamma = 1.0f,
                    sharpen = 0.40f,
                    localContrast = 0.30f,
                    despeckle = false
                )
            }
        }
    }
}

object OledImageConverter {
    const val WIDTH = 128
    const val HEIGHT = 64
    const val FRAME_BYTES = 1024

    private val BAYER_4 = arrayOf(
        intArrayOf(0, 8, 2, 10),
        intArrayOf(12, 4, 14, 6),
        intArrayOf(3, 11, 1, 9),
        intArrayOf(15, 7, 13, 5)
    )

    private val BAYER_8 = arrayOf(
        intArrayOf(0, 48, 12, 60, 3, 51, 15, 63),
        intArrayOf(32, 16, 44, 28, 35, 19, 47, 31),
        intArrayOf(8, 56, 4, 52, 11, 59, 7, 55),
        intArrayOf(40, 24, 36, 20, 43, 27, 39, 23),
        intArrayOf(2, 50, 14, 62, 1, 49, 13, 61),
        intArrayOf(34, 18, 46, 30, 33, 17, 45, 29),
        intArrayOf(10, 58, 6, 54, 9, 57, 5, 53),
        intArrayOf(42, 26, 38, 22, 41, 25, 37, 21)
    )

    fun convert(source: Bitmap, params: ConvertParams): ByteArray {
        val scaled = renderTo128x64(source, params)
        val pixels = IntArray(WIDTH * HEIGHT)
        scaled.getPixels(pixels, 0, WIDTH, 0, 0, WIDTH, HEIGHT)
        scaled.recycle()

        val luma = FloatArray(WIDTH * HEIGHT)
        for (i in pixels.indices) {
            val c = pixels[i]
            val a = Color.alpha(c) / 255f
            val r = Color.red(c) * a
            val g = Color.green(c) * a
            val b = Color.blue(c) * a
            luma[i] = (0.299f * r + 0.587f * g + 0.114f * b).coerceIn(0f, 255f)
        }

        if (params.localContrast > 0.01f) {
            applyLocalContrast(luma, params.localContrast.coerceIn(0f, 1f))
        }

        // Brightness, contrast & gamma shaping
        val invGamma = 1.0f / params.gamma.coerceIn(0.4f, 2.5f)
        for (i in luma.indices) {
            var v = (luma[i] / 255f).pow(invGamma) * 255f
            v = ((v - 128f) * params.contrast) + 128f + params.brightness
            luma[i] = v.coerceIn(0f, 255f)
        }

        // Unsharp mask prior to 1-bit quantization keeps eyes & fine detail sharp
        if (params.sharpen > 0.01f) {
            applyUnsharpMask(luma, params.sharpen.coerceIn(0f, 1.5f))
        }

        var binary = when (params.algo) {
            OledAlgo.ATKINSON -> binarizeAtkinson(luma, params.thresholdOffset)
            OledAlgo.FLOYD_STEINBERG -> binarizeFloydSteinberg(luma, params.thresholdOffset)
            OledAlgo.BAYER_4X4 -> binarizeBayer4(luma, params.thresholdOffset)
            OledAlgo.BAYER_8X8 -> binarizeBayer8(luma, params.thresholdOffset)
            OledAlgo.ADAPTIVE_LOCAL -> binarizeAdaptiveLocal(luma, params.thresholdOffset)
            OledAlgo.SOBEL_EDGE -> binarizeSobelEdge(luma, params.thresholdOffset)
            OledAlgo.OTSU_HARD -> binarizeOtsu(luma, params.thresholdOffset)
        }

        if (params.invert) {
            for (i in binary.indices) binary[i] = !binary[i]
        }
        if (params.thicken) {
            binary = dilatePlus(binary)
        }
        if (params.despeckle) {
            despeckle(binary)
        }

        return packXbm(binary)
    }

    private fun renderTo128x64(source: Bitmap, params: ConvertParams): Bitmap {
        val out = Bitmap.createBitmap(WIDTH, HEIGHT, Bitmap.Config.ARGB_8888)
        val canvas = Canvas(out)
        canvas.drawColor(Color.BLACK)

        val sw = source.width.toFloat().coerceAtLeast(1f)
        val sh = source.height.toFloat().coerceAtLeast(1f)
        val baseScale = if (params.fitCover) {
            max(WIDTH / sw, HEIGHT / sh)
        } else {
            min(WIDTH / sw, HEIGHT / sh)
        }
        val finalScale = baseScale * params.zoom.coerceIn(0.3f, 5.0f)

        val matrix = Matrix().apply {
            postTranslate(-sw / 2f, -sh / 2f)
            postRotate(params.rotationDeg)
            postScale(finalScale, finalScale)
            postTranslate(
                WIDTH / 2f + params.panX * (WIDTH / 2f),
                HEIGHT / 2f + params.panY * (HEIGHT / 2f)
            )
        }
        val paint = Paint(Paint.ANTI_ALIAS_FLAG or Paint.FILTER_BITMAP_FLAG)
        canvas.drawBitmap(source, matrix, paint)
        return out
    }

    private fun applyLocalContrast(luma: FloatArray, strength: Float) {
        // 8x4 tile grid (each tile 16x16 px) smooth percentile contrast stretch
        val tilesX = 8
        val tilesY = 4
        val tileW = WIDTH / tilesX
        val tileH = HEIGHT / tilesY
        val tileMin = FloatArray(tilesX * tilesY)
        val tileMax = FloatArray(tilesX * tilesY)

        for (ty in 0 until tilesY) {
            for (tx in 0 until tilesX) {
                var lo = 255f
                var hi = 0f
                val x0 = tx * tileW
                val y0 = ty * tileH
                for (y in y0 until y0 + tileH) {
                    val row = y * WIDTH
                    for (x in x0 until x0 + tileW) {
                        val v = luma[row + x]
                        if (v < lo) lo = v
                        if (v > hi) hi = v
                    }
                }
                // Avoid blowing up uniform flat areas
                val span = max(48f, hi - lo)
                val center = (lo + hi) * 0.5f
                tileMin[ty * tilesX + tx] = (center - span * 0.5f).coerceAtLeast(0f)
                tileMax[ty * tilesX + tx] = (center + span * 0.5f).coerceAtMost(255f)
            }
        }

        for (y in 0 until HEIGHT) {
            val fy = ((y + 0.5f) / tileH - 0.5f).coerceIn(0f, (tilesY - 1).toFloat())
            val ty0 = fy.toInt()
            val ty1 = min(tilesY - 1, ty0 + 1)
            val wy = fy - ty0
            val row = y * WIDTH
            for (x in 0 until WIDTH) {
                val fx = ((x + 0.5f) / tileW - 0.5f).coerceIn(0f, (tilesX - 1).toFloat())
                val tx0 = fx.toInt()
                val tx1 = min(tilesX - 1, tx0 + 1)
                val wx = fx - tx0

                val lo0 = tileMin[ty0 * tilesX + tx0] * (1f - wx) + tileMin[ty0 * tilesX + tx1] * wx
                val lo1 = tileMin[ty1 * tilesX + tx0] * (1f - wx) + tileMin[ty1 * tilesX + tx1] * wx
                val lo = lo0 * (1f - wy) + lo1 * wy

                val hi0 = tileMax[ty0 * tilesX + tx0] * (1f - wx) + tileMax[ty0 * tilesX + tx1] * wx
                val hi1 = tileMax[ty1 * tilesX + tx0] * (1f - wx) + tileMax[ty1 * tilesX + tx1] * wx
                val hi = hi0 * (1f - wy) + hi1 * wy

                val orig = luma[row + x]
                val stretched = (((orig - lo) / max(1f, hi - lo)) * 255f).coerceIn(0f, 255f)
                luma[row + x] = orig * (1f - strength) + stretched * strength
            }
        }
    }

    private fun applyUnsharpMask(luma: FloatArray, amount: Float) {
        val copy = luma.copyOf()
        for (y in 1 until HEIGHT - 1) {
            val rPrev = (y - 1) * WIDTH
            val rCur = y * WIDTH
            val rNext = (y + 1) * WIDTH
            for (x in 1 until WIDTH - 1) {
                val blur = (
                    copy[rPrev + x] + copy[rNext + x] +
                    copy[rCur + x - 1] + copy[rCur + x + 1] +
                    4f * copy[rCur + x]
                ) / 8f
                val sharp = copy[rCur + x] + amount * (copy[rCur + x] - blur)
                luma[rCur + x] = sharp.coerceIn(0f, 255f)
            }
        }
    }

    private fun binarizeAtkinson(luma: FloatArray, offset: Float): BooleanArray {
        val buf = luma.copyOf()
        val out = BooleanArray(WIDTH * HEIGHT)
        val thresh = 128f + offset
        for (y in 0 until HEIGHT) {
            val row = y * WIDTH
            for (x in 0 until WIDTH) {
                val idx = row + x
                val oldVal = buf[idx]
                val white = oldVal >= thresh
                out[idx] = white
                val errDiv8 = (oldVal - if (white) 255f else 0f) / 8f
                if (x + 1 < WIDTH) buf[idx + 1] += errDiv8
                if (x + 2 < WIDTH) buf[idx + 2] += errDiv8
                if (y + 1 < HEIGHT) {
                    val nr = idx + WIDTH
                    if (x - 1 >= 0) buf[nr - 1] += errDiv8
                    buf[nr] += errDiv8
                    if (x + 1 < WIDTH) buf[nr + 1] += errDiv8
                }
                if (y + 2 < HEIGHT) buf[idx + WIDTH * 2] += errDiv8
            }
        }
        return out
    }

    private fun binarizeFloydSteinberg(luma: FloatArray, offset: Float): BooleanArray {
        val buf = luma.copyOf()
        val out = BooleanArray(WIDTH * HEIGHT)
        val thresh = 128f + offset
        for (y in 0 until HEIGHT) {
            val leftToRight = (y and 1) == 0
            val dir = if (leftToRight) 1 else -1
            var x = if (leftToRight) 0 else WIDTH - 1
            while (x in 0 until WIDTH) {
                val idx = y * WIDTH + x
                val oldVal = buf[idx]
                val white = oldVal >= thresh
                out[idx] = white
                val err = oldVal - if (white) 255f else 0f
                if (x + dir in 0 until WIDTH) buf[idx + dir] += err * (7f / 16f)
                if (y + 1 < HEIGHT) {
                    val nr = idx + WIDTH
                    if (x - dir in 0 until WIDTH) buf[nr - dir] += err * (3f / 16f)
                    buf[nr] += err * (5f / 16f)
                    if (x + dir in 0 until WIDTH) buf[nr + dir] += err * (1f / 16f)
                }
                x += dir
            }
        }
        return out
    }

    private fun binarizeBayer4(luma: FloatArray, offset: Float): BooleanArray {
        val out = BooleanArray(WIDTH * HEIGHT)
        for (y in 0 until HEIGHT) {
            val bRow = BAYER_4[y and 3]
            val row = y * WIDTH
            for (x in 0 until WIDTH) {
                val thresh = ((bRow[x and 3] + 0.5f) / 16f) * 255f + offset
                out[row + x] = luma[row + x] >= thresh
            }
        }
        return out
    }

    private fun binarizeBayer8(luma: FloatArray, offset: Float): BooleanArray {
        val out = BooleanArray(WIDTH * HEIGHT)
        for (y in 0 until HEIGHT) {
            val bRow = BAYER_8[y and 7]
            val row = y * WIDTH
            for (x in 0 until WIDTH) {
                val thresh = ((bRow[x and 7] + 0.5f) / 64f) * 255f + offset
                out[row + x] = luma[row + x] >= thresh
            }
        }
        return out
    }

    private fun binarizeAdaptiveLocal(luma: FloatArray, offset: Float): BooleanArray {
        // Bradley-Roth integral image adaptive threshold (radius = 7)
        val integral = DoubleArray((WIDTH + 1) * (HEIGHT + 1))
        val iw = WIDTH + 1
        for (y in 1..HEIGHT) {
            var rowSum = 0.0
            for (x in 1..WIDTH) {
                rowSum += luma[(y - 1) * WIDTH + (x - 1)]
                integral[y * iw + x] = integral[(y - 1) * iw + x] + rowSum
            }
        }

        val out = BooleanArray(WIDTH * HEIGHT)
        val radius = 7
        val ratio = (0.90f - (offset / 400f)).coerceIn(0.65f, 1.15f)
        for (y in 0 until HEIGHT) {
            val y0 = max(0, y - radius)
            val y1 = min(HEIGHT - 1, y + radius)
            for (x in 0 until WIDTH) {
                val x0 = max(0, x - radius)
                val x1 = min(WIDTH - 1, x + radius)
                val count = (x1 - x0 + 1) * (y1 - y0 + 1)
                val sum = integral[(y1 + 1) * iw + (x1 + 1)] -
                    integral[y0 * iw + (x1 + 1)] -
                    integral[(y1 + 1) * iw + x0] +
                    integral[y0 * iw + x0]
                val mean = (sum / count).toFloat()
                val idx = y * WIDTH + x
                out[idx] = luma[idx] >= (mean * ratio + offset * 0.35f)
            }
        }
        return out
    }

    private fun binarizeSobelEdge(luma: FloatArray, offset: Float): BooleanArray {
        val out = BooleanArray(WIDTH * HEIGHT)
        val edgeThresh = (68f + offset).coerceIn(18f, 220f)
        for (y in 1 until HEIGHT - 1) {
            val r0 = (y - 1) * WIDTH
            val r1 = y * WIDTH
            val r2 = (y + 1) * WIDTH
            for (x in 1 until WIDTH - 1) {
                val gx = -luma[r0 + x - 1] + luma[r0 + x + 1] -
                    2f * luma[r1 + x - 1] + 2f * luma[r1 + x + 1] -
                    luma[r2 + x - 1] + luma[r2 + x + 1]
                val gy = -luma[r0 + x - 1] - 2f * luma[r0 + x] - luma[r0 + x + 1] +
                    luma[r2 + x - 1] + 2f * luma[r2 + x] + luma[r2 + x + 1]
                val mag = sqrt(gx * gx + gy * gy)
                out[r1 + x] = mag >= edgeThresh
            }
        }
        return out
    }

    private fun binarizeOtsu(luma: FloatArray, offset: Float): BooleanArray {
        val hist = IntArray(256)
        for (v in luma) {
            hist[v.roundToInt().coerceIn(0, 255)]++
        }
        val total = luma.size
        var sumAll = 0.0
        for (t in 0..255) sumAll += t * hist[t]

        var sumB = 0.0
        var wB = 0
        var maxVar = -1.0
        var bestT = 128

        for (t in 0..255) {
            wB += hist[t]
            if (wB == 0) continue
            val wF = total - wB
            if (wF == 0) break
            sumB += t * hist[t]
            val mB = sumB / wB
            val mF = (sumAll - sumB) / wF
            val diff = mB - mF
            val varBetween = wB.toDouble() * wF.toDouble() * diff * diff
            if (varBetween > maxVar) {
                maxVar = varBetween
                bestT = t
            }
        }

        val finalT = (bestT + offset).coerceIn(10f, 245f)
        return BooleanArray(luma.size) { i -> luma[i] >= finalT }
    }

    private fun dilatePlus(src: BooleanArray): BooleanArray {
        val dst = src.copyOf()
        for (y in 1 until HEIGHT - 1) {
            val row = y * WIDTH
            for (x in 1 until WIDTH - 1) {
                if (src[row + x]) {
                    dst[row + x + 1] = true
                    dst[row + WIDTH + x] = true
                }
            }
        }
        return dst
    }

    private fun despeckle(bits: BooleanArray) {
        val snap = bits.copyOf()
        for (y in 1 until HEIGHT - 1) {
            val row = y * WIDTH
            for (x in 1 until WIDTH - 1) {
                val c = snap[row + x]
                val sameNeighbors =
                    (if (snap[row + x - 1] == c) 1 else 0) +
                    (if (snap[row + x + 1] == c) 1 else 0) +
                    (if (snap[row - WIDTH + x] == c) 1 else 0) +
                    (if (snap[row + WIDTH + x] == c) 1 else 0)
                if (sameNeighbors == 0) {
                    bits[row + x] = !c
                }
            }
        }
    }

    fun packXbm(bits: BooleanArray): ByteArray {
        val out = ByteArray(FRAME_BYTES)
        for (y in 0 until HEIGHT) {
            val rowBit = y * WIDTH
            val rowByte = y * 16
            for (bx in 0 until 16) {
                var b = 0
                val x0 = bx * 8
                for (bit in 0 until 8) {
                    if (bits[rowBit + x0 + bit]) {
                        b = b or (1 shl bit)
                    }
                }
                out[rowByte + bx] = b.toByte()
            }
        }
        return out
    }

    fun applyBrush(frame1024: ByteArray, px: Int, py: Int, white: Boolean, radius: Int): ByteArray {
        val out = frame1024.copyOf(FRAME_BYTES)
        for (dy in -(radius - 1) until radius) {
            val y = py + dy
            if (y !in 0 until HEIGHT) continue
            for (dx in -(radius - 1) until radius) {
                val x = px + dx
                if (x !in 0 until WIDTH) continue
                val idx = y * 16 + (x ushr 3)
                val mask = 1 shl (x and 7)
                var cur = out[idx].toInt() and 0xFF
                cur = if (white) (cur or mask) else (cur and mask.inv())
                out[idx] = cur.toByte()
            }
        }
        return out
    }

    fun blankFrame(): ByteArray = ByteArray(FRAME_BYTES)

    fun invertFrame(frame1024: ByteArray): ByteArray = ByteArray(FRAME_BYTES) { i ->
        ((frame1024[i].toInt() and 0xFF) xor 0xFF).toByte()
    }

    fun frameToPreviewBitmap(
        frame1024: ByteArray,
        onColor: Int = Color.parseColor("#67E8F9"),
        offColor: Int = Color.parseColor("#04070D")
    ): Bitmap {
        val pixels = IntArray(WIDTH * HEIGHT)
        for (y in 0 until HEIGHT) {
            val rowByte = y * 16
            val rowPx = y * WIDTH
            for (bx in 0 until 16) {
                val b = frame1024[rowByte + bx].toInt() and 0xFF
                val x0 = bx * 8
                for (bit in 0 until 8) {
                    pixels[rowPx + x0 + bit] = if (((b ushr bit) and 1) != 0) onColor else offColor
                }
            }
        }
        return Bitmap.createBitmap(pixels, WIDTH, HEIGHT, Bitmap.Config.ARGB_8888)
    }
}
