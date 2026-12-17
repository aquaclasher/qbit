package com.mochi.companion.imaging

import android.content.Context
import android.graphics.Bitmap
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Movie
import android.media.MediaMetadataRetriever
import android.net.Uri
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.withContext

data class DecodedSourceClip(
    val fps: Int,
    val frames: List<Bitmap>,
    val sourceDurationMs: Long
)

object MediaFrameExtractor {
    private const val MAX_CLIP_FRAMES = 120
    private const val MAX_FRAME_EDGE = 320

    suspend fun extractSourceFrames(
        context: Context,
        uri: Uri,
        fps: Int,
        trimStartFrac: Float,
        trimEndFrac: Float,
        onProgress: (Float) -> Unit
    ): Result<DecodedSourceClip> = withContext(Dispatchers.IO) {
        runCatching {
            val cleanFps = fps.coerceIn(4, 22)
            val mime = context.contentResolver.getType(uri).orEmpty()
            val bytesHead = context.contentResolver.openInputStream(uri)?.use { stream ->
                ByteArray(6).also { buf -> stream.read(buf) }
            } ?: ByteArray(0)
            val isGif = mime.contains("gif", ignoreCase = true) ||
                (bytesHead.size >= 3 && bytesHead[0] == 'G'.code.toByte() &&
                    bytesHead[1] == 'I'.code.toByte() && bytesHead[2] == 'F'.code.toByte())

            if (isGif) {
                extractGif(context, uri, cleanFps, trimStartFrac, trimEndFrac, onProgress)
            } else {
                extractVideo(context, uri, cleanFps, trimStartFrac, trimEndFrac, onProgress)
            }
        }
    }

    private fun downscaleCompactRgb565(src: Bitmap): Bitmap {
        val sw = src.width.coerceAtLeast(1)
        val sh = src.height.coerceAtLeast(1)
        val scale = if (maxOf(sw, sh) > MAX_FRAME_EDGE) {
            MAX_FRAME_EDGE.toFloat() / maxOf(sw, sh).toFloat()
        } else {
            1f
        }
        val tw = (sw * scale).toInt().coerceAtLeast(1)
        val th = (sh * scale).toInt().coerceAtLeast(1)
        val out = Bitmap.createBitmap(tw, th, Bitmap.Config.RGB_565)
        val canvas = Canvas(out)
        val paint = android.graphics.Paint(android.graphics.Paint.FILTER_BITMAP_FLAG)
        canvas.drawBitmap(
            src,
            android.graphics.Rect(0, 0, sw, sh),
            android.graphics.Rect(0, 0, tw, th),
            paint
        )
        return out
    }

    @Suppress("DEPRECATION")
    private fun extractGif(
        context: Context,
        uri: Uri,
        fps: Int,
        trimStartFrac: Float,
        trimEndFrac: Float,
        onProgress: (Float) -> Unit
    ): DecodedSourceClip {
        val raw = context.contentResolver.openInputStream(uri)?.use { it.readBytes() }
            ?: error("Unable to read GIF")
        val movie = Movie.decodeByteArray(raw, 0, raw.size) ?: error("Invalid GIF file")
        val totalMs = movie.duration().coerceAtLeast(1000)
        val startFrac = trimStartFrac.coerceIn(0f, 0.90f)
        val endFrac = trimEndFrac.coerceIn(startFrac + 0.05f, 1.0f)
        val startMs = (totalMs * startFrac).toInt()
        val endMs = (totalMs * endFrac).toInt()
        val stepMs = (1000 / fps).coerceAtLeast(45)

        val mw = movie.width().coerceAtLeast(1)
        val mh = movie.height().coerceAtLeast(1)
        val workBmp = Bitmap.createBitmap(mw, mh, Bitmap.Config.ARGB_8888)
        val canvas = Canvas(workBmp)

        val outFrames = mutableListOf<Bitmap>()
        var t = startMs
        val estCount = (((endMs - startMs) / stepMs) + 1).coerceIn(1, MAX_CLIP_FRAMES)
        while (t <= endMs && outFrames.size < MAX_CLIP_FRAMES) {
            movie.setTime(t)
            canvas.drawColor(Color.BLACK)
            movie.draw(canvas, 0f, 0f)
            outFrames.add(downscaleCompactRgb565(workBmp))
            onProgress((outFrames.size.toFloat() / estCount.toFloat()).coerceIn(0f, 1f))
            t += stepMs
        }
        workBmp.recycle()

        if (outFrames.isEmpty()) error("GIF produced zero frames")
        return DecodedSourceClip(fps = fps, frames = outFrames, sourceDurationMs = totalMs.toLong())
    }

    private fun extractVideo(
        context: Context,
        uri: Uri,
        fps: Int,
        trimStartFrac: Float,
        trimEndFrac: Float,
        onProgress: (Float) -> Unit
    ): DecodedSourceClip {
        val mmr = MediaMetadataRetriever()
        try {
            mmr.setDataSource(context, uri)
            val durMs = mmr.extractMetadata(MediaMetadataRetriever.METADATA_KEY_DURATION)
                ?.toLongOrNull()?.coerceAtLeast(200L) ?: 2000L

            val startFrac = trimStartFrac.coerceIn(0f, 0.90f)
            val endFrac = trimEndFrac.coerceIn(startFrac + 0.05f, 1.0f)
            val startUs = (durMs * startFrac * 1000.0).toLong()
            val endUs = (durMs * endFrac * 1000.0).toLong()
            val stepUs = 1_000_000L / fps.toLong()

            val estCount = (((endUs - startUs) / stepUs) + 1L).toInt().coerceIn(1, MAX_CLIP_FRAMES)
            val outFrames = mutableListOf<Bitmap>()
            var tUs = startUs
            while (tUs <= endUs && outFrames.size < MAX_CLIP_FRAMES) {
                val bmp = mmr.getFrameAtTime(tUs, MediaMetadataRetriever.OPTION_CLOSEST)
                    ?: mmr.getFrameAtTime(tUs, MediaMetadataRetriever.OPTION_CLOSEST_SYNC)
                if (bmp != null) {
                    outFrames.add(downscaleCompactRgb565(bmp))
                    bmp.recycle()
                }
                onProgress((outFrames.size.toFloat() / estCount.toFloat()).coerceIn(0f, 1f))
                tUs += stepUs
            }
            if (outFrames.isEmpty()) error("Video produced zero frames")
            return DecodedSourceClip(fps = fps, frames = outFrames, sourceDurationMs = durMs)
        } finally {
            runCatching { mmr.release() }
        }
    }
}
