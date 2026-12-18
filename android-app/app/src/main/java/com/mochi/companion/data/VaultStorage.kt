package com.mochi.companion.data

import android.content.Context
import android.graphics.Bitmap
import android.graphics.Color
import android.net.Uri
import androidx.documentfile.provider.DocumentFile
import com.mochi.companion.imaging.OledImageConverter
import org.json.JSONArray
import org.json.JSONObject
import java.io.ByteArrayInputStream
import java.io.ByteArrayOutputStream
import java.io.DataInputStream
import java.io.DataOutputStream
import java.io.File
import java.util.UUID

class VaultStorage(context: Context) {
    private val appContext = context.applicationContext
    private val internalDir = File(appContext.filesDir, "vault").apply { mkdirs() }
    private var linkedTreeUri: Uri? = AppPrefs(appContext).vaultTreeUri
        .takeIf { it.isNotBlank() }
        ?.let { runCatching { Uri.parse(it) }.getOrNull() }

    private fun getWritableTreeRoot(): DocumentFile? {
        val u = linkedTreeUri ?: return null
        val doc = runCatching { DocumentFile.fromTreeUri(appContext, u) }.getOrNull() ?: return null
        return if (doc.exists() && doc.canRead() && doc.canWrite()) doc else null
    }

    fun isUsingCustomFolder(): Boolean = getWritableTreeRoot() != null

    fun setTreeUri(uri: Uri?) {
        linkedTreeUri = uri
    }

    fun loadAll(): List<VaultItem> {
        val indexBytes = readFileBytes("index.json") ?: return emptyList()
        return runCatching {
            val arr = JSONArray(String(indexBytes, Charsets.UTF_8))
            val out = mutableListOf<VaultItem>()
            for (i in 0 until arr.length()) {
                val o = arr.getJSONObject(i)
                val id = o.getString("id")
                val type = VaultItemType.valueOf(o.getString("type"))
                val ext = if (type == VaultItemType.STICKER) "mxbm" else "mclip"
                val raw = readFileBytes("$id.$ext") ?: continue
                val preview = extractPreview(raw, type) ?: continue
                out.add(
                    VaultItem(
                        id = id,
                        name = o.getString("name"),
                        type = type,
                        fps = o.optInt("fps", 12),
                        frameCount = o.optInt("frameCount", 1),
                        createdAtMs = o.optLong("createdAtMs", 0L),
                        previewFrame = preview
                    )
                )
            }
            out.sortedByDescending { it.createdAtMs }
        }.getOrDefault(emptyList())
    }

    fun saveSticker(name: String, frame1024: ByteArray): VaultItem {
        val id = UUID.randomUUID().toString().take(8)
        val cleanName = name.trim().ifEmpty { "Sticker $id" }
        val packed = frame1024.copyOf(1024)
        writeFileBytes("$id.mxbm", packed, "application/octet-stream")
        exportStickerPngIfLinked(cleanName, id, packed)

        val item = VaultItem(
            id = id,
            name = cleanName,
            type = VaultItemType.STICKER,
            fps = 1,
            frameCount = 1,
            createdAtMs = System.currentTimeMillis(),
            previewFrame = packed
        )
        upsertIndex(item)
        return item
    }

    fun saveClip(name: String, fps: Int, frames: List<ByteArray>): VaultItem {
        val id = UUID.randomUUID().toString().take(8)
        val cleanName = name.trim().ifEmpty { "Clip $id" }
        val baos = ByteArrayOutputStream()
        DataOutputStream(baos).use { dos ->
            dos.writeInt(fps)
            dos.writeInt(frames.size)
            frames.forEach { dos.write(it, 0, 1024) }
        }
        writeFileBytes("$id.mclip", baos.toByteArray(), "application/octet-stream")
        val item = VaultItem(
            id = id,
            name = cleanName,
            type = VaultItemType.CLIP,
            fps = fps,
            frameCount = frames.size,
            createdAtMs = System.currentTimeMillis(),
            previewFrame = frames.first().copyOf(1024)
        )
        upsertIndex(item)
        return item
    }

    fun loadStickerFrame(id: String): ByteArray? {
        val bytes = readFileBytes("$id.mxbm") ?: return null
        return if (bytes.size >= 1024) bytes.copyOf(1024) else null
    }

    fun loadClipFrames(id: String): Pair<Int, List<ByteArray>>? {
        val bytes = readFileBytes("$id.mclip") ?: return null
        return runCatching {
            DataInputStream(ByteArrayInputStream(bytes)).use { dis ->
                val fps = dis.readInt()
                val count = dis.readInt()
                val frames = List(count) {
                    ByteArray(1024).also { dis.readFully(it) }
                }
                fps to frames
            }
        }.getOrNull()
    }

    fun delete(item: VaultItem) {
        val ext = if (item.type == VaultItemType.STICKER) "mxbm" else "mclip"
        deleteFile("${item.id}.$ext")
        if (item.type == VaultItemType.STICKER) {
            val safe = sanitizeFileName(item.name)
            deleteFile("${safe}_${item.id}.png")
        }
        val remaining = loadIndexArray().let { arr ->
            JSONArray().apply {
                for (i in 0 until arr.length()) {
                    val o = arr.getJSONObject(i)
                    if (o.optString("id") != item.id) put(o)
                }
            }
        }
        writeFileBytes("index.json", remaining.toString().toByteArray(Charsets.UTF_8), "application/json")
    }

    fun migrateToTree(newTreeUri: Uri): Boolean {
        val newRoot = runCatching { DocumentFile.fromTreeUri(appContext, newTreeUri) }.getOrNull()
            ?: return false
        if (!newRoot.exists() || !newRoot.canWrite()) return false

        // Collect existing items from the current source before switching root
        val curItems = loadAll()
        val payloadMap = mutableMapOf<String, ByteArray>()
        for (item in curItems) {
            val ext = if (item.type == VaultItemType.STICKER) "mxbm" else "mclip"
            val bytes = readFileBytes("${item.id}.$ext")
            if (bytes != null) {
                payloadMap["${item.id}.$ext"] = bytes
            }
        }

        // Switch root and merge existing index.json inside destination if already populated
        linkedTreeUri = newTreeUri
        val destArr = loadIndexArray()
        val seenIds = mutableSetOf<String>()
        for (i in 0 until destArr.length()) {
            destArr.optJSONObject(i)?.optString("id")?.let { seenIds.add(it) }
        }

        for (item in curItems) {
            val ext = if (item.type == VaultItemType.STICKER) "mxbm" else "mclip"
            val bytes = payloadMap["${item.id}.$ext"] ?: continue
            writeFileBytes("${item.id}.$ext", bytes, "application/octet-stream")
            if (item.type == VaultItemType.STICKER && bytes.size >= 1024) {
                exportStickerPngIfLinked(item.name, item.id, bytes.copyOf(1024))
            }
            if (item.id !in seenIds) {
                destArr.put(itemToJson(item))
                seenIds.add(item.id)
            }
        }
        writeFileBytes("index.json", destArr.toString().toByteArray(Charsets.UTF_8), "application/json")
        return true
    }

    private fun exportStickerPngIfLinked(name: String, id: String, frame1024: ByteArray) {
        if (getWritableTreeRoot() == null) return
        runCatching {
            val rawBmp = OledImageConverter.frameToPreviewBitmap(frame1024, Color.WHITE, Color.BLACK)
            val scaled = Bitmap.createScaledBitmap(rawBmp, 512, 256, false)
            rawBmp.recycle()
            val baos = ByteArrayOutputStream()
            scaled.compress(Bitmap.CompressFormat.PNG, 100, baos)
            scaled.recycle()
            val safe = sanitizeFileName(name)
            writeFileBytes("${safe}_${id}.png", baos.toByteArray(), "image/png")
        }
    }

    private fun sanitizeFileName(raw: String): String {
        val cleaned = raw.replace(Regex("[^a-zA-Z0-9_-]+"), "_").trim('_')
        return cleaned.ifEmpty { "sticker" }.take(24)
    }

    private fun idDotExt(id: String, ext: String) = "$id.$ext"

    private fun extractPreview(bytes: ByteArray, type: VaultItemType): ByteArray? {
        return if (type == VaultItemType.STICKER) {
            if (bytes.size >= 1024) bytes.copyOf(1024) else null
        } else {
            if (bytes.size >= 1032) bytes.copyOfRange(8, 1032) else null
        }
    }

    private fun readFileBytes(fileName: String): ByteArray? {
        val root = getWritableTreeRoot()
        if (root != null) {
            val doc = root.findFile(fileName) ?: return null
            return runCatching {
                appContext.contentResolver.openInputStream(doc.uri)?.use { it.readBytes() }
            }.getOrNull()
        }
        val f = File(internalDir, fileName)
        return if (f.exists()) runCatching { f.readBytes() }.getOrNull() else null
    }

    private fun writeFileBytes(fileName: String, data: ByteArray, mimeType: String) {
        val root = getWritableTreeRoot()
        if (root != null) {
            runCatching {
                root.findFile(fileName)?.delete()
                val created = root.createFile(mimeType, fileName) ?: return
                appContext.contentResolver.openOutputStream(created.uri)?.use { it.write(data) }
            }
            return
        }
        File(internalDir, fileName).writeBytes(data)
    }

    private fun deleteFile(fileName: String) {
        val root = getWritableTreeRoot()
        if (root != null) {
            runCatching { root.findFile(fileName)?.delete() }
            return
        }
        File(internalDir, fileName).delete()
    }

    private fun loadIndexArray(): JSONArray {
        val bytes = readFileBytes("index.json") ?: return JSONArray()
        return runCatching { JSONArray(String(bytes, Charsets.UTF_8)) }.getOrDefault(JSONArray())
    }

    private fun itemToJson(item: VaultItem): JSONObject = JSONObject().apply {
        put("id", item.id)
        put("name", item.name)
        put("type", item.type.name)
        put("fps", item.fps)
        put("frameCount", item.frameCount)
        put("createdAtMs", item.createdAtMs)
    }

    private fun upsertIndex(item: VaultItem) {
        val arr = loadIndexArray()
        arr.put(itemToJson(item))
        writeFileBytes("index.json", arr.toString().toByteArray(Charsets.UTF_8), "application/json")
    }
}
