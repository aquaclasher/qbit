package com.mochi.companion.data

import android.content.Context
import org.json.JSONArray
import org.json.JSONObject
import java.io.ByteArrayInputStream
import java.io.ByteArrayOutputStream
import java.io.DataInputStream
import java.io.DataOutputStream
import java.io.File
import java.util.UUID

class VaultStorage(context: Context) {
    private val vaultDir = File(context.filesDir, "vault").apply { mkdirs() }
    private val indexFile = File(vaultDir, "index.json")

    fun loadAll(): List<VaultItem> {
        if (!indexFile.exists()) return emptyList()
        return runCatching {
            val arr = JSONArray(indexFile.readText())
            val out = mutableListOf<VaultItem>()
            for (i in 0 until arr.length()) {
                val o = arr.getJSONObject(i)
                val id = o.getString("id")
                val type = VaultItemType.valueOf(o.getString("type"))
                val dataFile = dataFileFor(id, type)
                if (!dataFile.exists()) continue
                val preview = readPreviewFrame(dataFile, type) ?: continue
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
        dataFileFor(id, VaultItemType.STICKER).writeBytes(frame1024.copyOf(1024))
        val item = VaultItem(
            id = id,
            name = cleanName,
            type = VaultItemType.STICKER,
            fps = 1,
            frameCount = 1,
            createdAtMs = System.currentTimeMillis(),
            previewFrame = frame1024.copyOf(1024)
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
        dataFileFor(id, VaultItemType.CLIP).writeBytes(baos.toByteArray())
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
        val f = dataFileFor(id, VaultItemType.STICKER)
        if (!f.exists()) return null
        val bytes = f.readBytes()
        return if (bytes.size >= 1024) bytes.copyOf(1024) else null
    }

    fun loadClipFrames(id: String): Pair<Int, List<ByteArray>>? {
        val f = dataFileFor(id, VaultItemType.CLIP)
        if (!f.exists()) return null
        return runCatching {
            DataInputStream(ByteArrayInputStream(f.readBytes())).use { dis ->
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
        dataFileFor(item.id, item.type).delete()
        val remaining = loadIndexArray().let { arr ->
            JSONArray().apply {
                for (i in 0 until arr.length()) {
                    val o = arr.getJSONObject(i)
                    if (o.optString("id") != item.id) put(o)
                }
            }
        }
        indexFile.writeText(remaining.toString())
    }

    private fun readPreviewFrame(file: File, type: VaultItemType): ByteArray? = runCatching {
        val bytes = file.readBytes()
        if (type == VaultItemType.STICKER) {
            if (bytes.size >= 1024) bytes.copyOf(1024) else null
        } else {
            if (bytes.size >= 1032) bytes.copyOfRange(8, 1032) else null
        }
    }.getOrNull()

    private fun dataFileFor(id: String, type: VaultItemType): File {
        val ext = if (type == VaultItemType.STICKER) "mxbm" else "mclip"
        return File(vaultDir, "$id.$ext")
    }

    private fun loadIndexArray(): JSONArray {
        if (!indexFile.exists()) return JSONArray()
        return runCatching { JSONArray(indexFile.readText()) }.getOrDefault(JSONArray())
    }

    private fun upsertIndex(item: VaultItem) {
        val arr = loadIndexArray()
        val o = JSONObject().apply {
            put("id", item.id)
            put("name", item.name)
            put("type", item.type.name)
            put("fps", item.fps)
            put("frameCount", item.frameCount)
            put("createdAtMs", item.createdAtMs)
        }
        arr.put(o)
        indexFile.writeText(arr.toString())
    }
}
