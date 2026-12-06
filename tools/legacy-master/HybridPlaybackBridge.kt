package com.nuvio.tv

import android.app.Activity
import android.content.Context
import android.content.ContextWrapper
import android.content.Intent
import android.net.Uri
import android.os.SystemClock
import java.util.UUID

/** Only a native-owned, in-process token can open the direct player. */
object HybridPlaybackBridge {
    private const val ACTION = "space.nuvio.legacymaster.PLAY"
    private const val EXTRA = "hybrid_request_id"
    data class Request(
        val id: String, val serial: Long, val profile: Int, val url: String, val title: String,
        val headers: Map<String, String>, val contentId: String, val contentType: String,
        val videoId: String, val season: Int, val episode: Int, val resumeMs: Long, val resumePct: Int
    )
    private data class Span(val start: Long, val end: Long)
    private class Visit(val request: Request) {
        var taken = false
        var position = 0L
        var duration = 0L
        var lastTime = 0L
        var lastPos = 0L
        var lastPlaying = false
        var valid = false
        var finished = false
        var dirty = false
        val spans = mutableListOf<Span>()
        fun viewed(): Long = spans.sumOf { it.end - it.start }
        fun addSpan(from: Long, to: Long) {
            var start = from
            var end = to
            if (end <= start) return
            var i = 0
            while (i < spans.size && spans[i].end < start) i++
            var j = i
            while (j < spans.size && spans[j].start <= end) {
                start = minOf(start, spans[j].start)
                end = maxOf(end, spans[j].end)
                j++
            }
            if (i == j && spans.size >= 64) return
            repeat(j - i) { spans.removeAt(i) }
            spans.add(i, Span(start, end))
        }
    }
    private var visit: Visit? = null

    // The legacy URL-only external hook is deliberately not an internal player entry.
    fun launch(activity: Activity, url: String, title: String): Boolean = false

    @Synchronized
    fun launchStructured(activity: Activity, url: String, title: String, rawHeaders: String,
        contentId: String, contentType: String, videoId: String, context: String,
        releaseLegacy: ((Boolean) -> Unit) -> Unit): Boolean {
        val fields = context.split('\t')
        if (fields.size != 6) return false
        val serial = fields[0].toLongOrNull()?.takeIf { it > 0 } ?: return false
        val profile = fields[1].toIntOrNull()?.takeIf { it > 0 } ?: return false
        val season = fields[2].toIntOrNull() ?: return false
        val episode = fields[3].toIntOrNull() ?: return false
        val resume = fields[4].toLongOrNull()?.takeIf { it >= 0 } ?: return false
        val pct = fields[5].toIntOrNull()?.takeIf { it in 0..100 } ?: return false
        if (url.length !in 1..32768 || url.any { it.isISOControl() }) return false
        val uri = Uri.parse(url)
        if (uri.scheme?.lowercase() !in setOf("http", "https") || uri.host.isNullOrBlank()) return false
        if (contentId.isBlank() || videoId.isBlank() || contentType !in setOf("movie", "series")) return false
        if (rawHeaders.length > 32768 || (contentType == "series" && (season < 0 || episode <= 0))) return false
        val headers = linkedMapOf<String, String>()
        for (line in rawHeaders.lineSequence()) {
            if (line.isBlank()) continue
            val sep = line.indexOf(':')
            if (sep <= 0) return false
            val name = line.substring(0, sep).trim()
            val value = line.substring(sep + 1).trim()
            if (!name.matches(Regex("[!#$%&'*+.^_|~0-9A-Za-z-]+")) || value.any { it.isISOControl() && it != '\t' }) return false
            if (name.equals("Range", true)) continue
            headers.keys.firstOrNull { it.equals(name, true) }?.let { headers.remove(it) }
            headers[name] = value
        }
        val request = Request(UUID.randomUUID().toString(), serial, profile, url, title.take(512),
            headers, contentId, contentType, videoId, season, episode, resume, pct)
        if (visit != null) return false
        visit = Visit(request)
        // Release is asynchronous. The native caller receives ownership
        // acceptance, not a promise that playback has already started.
        return try {
            releaseLegacy { released ->
                activity.runOnUiThread {
                    synchronized(this) {
                        if (visit?.request?.id != request.id || visit?.finished == true) return@runOnUiThread
                        if (!released || activity.isFinishing || activity.isDestroyed) {
                            finish(request.id)
                            android.widget.Toast.makeText(activity,
                                "Previous video resources did not release; playback was not started.",
                                android.widget.Toast.LENGTH_LONG).show()
                            return@runOnUiThread
                        }
                        try {
                            activity.startActivity(Intent(activity, LegacyMasterPlayerActivity::class.java)
                                .setAction(ACTION).putExtra(EXTRA, request.id))
                            android.util.Log.i("LegacyMaster", "Legacy resources released; direct official player launched")
                        } catch (_: Exception) {
                            finish(request.id)
                            android.widget.Toast.makeText(activity, "Unable to open official player.",
                                android.widget.Toast.LENGTH_LONG).show()
                        }
                    }
                }
            }
            true
        } catch (_: Exception) {
            visit = null
            false
        }
    }

    @Synchronized
    fun take(intent: Intent?, restoring: Boolean = false): Request? {
        val v = visit ?: return null
        if ((v.taken && !restoring) || v.finished || intent?.action != ACTION || intent.getStringExtra(EXTRA) != v.request.id) return null
        v.taken = true
        return v.request
    }

    @Synchronized
    fun requestFor(id: String?): Request? =
        visit?.takeIf { it.taken && !it.finished && it.request.id == id }?.request

    @Synchronized
    fun sample(id: String?, position: Long, duration: Long, playing: Boolean, ready: Boolean) {
        val v = visit?.takeIf { it.taken && !it.finished && it.request.id == id } ?: return
        if (!ready || duration < 60_000 || position < 0 || position > duration + 1000) {
            v.lastPlaying = false
            return
        }
        val now = SystemClock.elapsedRealtime()
        val elapsed = now - v.lastTime
        val delta = position - v.lastPos
        val base = if (v.request.resumeMs > 0) v.request.resumeMs else duration * v.request.resumePct / 100
        if (v.lastPlaying && playing && elapsed in 1..2000 && delta > 0 && delta <= elapsed * 2 + 200) {
            v.addSpan(maxOf(v.lastPos, base), position)
        }
        v.lastPlaying = playing
        v.lastTime = now
        v.lastPos = position
        v.position = position.coerceIn(0, duration)
        v.duration = duration
        v.valid = true
        v.dirty = true
    }

    @Synchronized
    fun finish(id: String?) {
        val v = visit?.takeIf { it.request.id == id } ?: return
        v.finished = true
        v.dirty = true
    }

    /** SDL consumes this mailbox on its own thread; never call native history from Compose. */
    @Synchronized
    fun drainProgress(): String {
        val v = visit ?: return ""
        if (!v.dirty) return ""
        v.dirty = false
        val result = listOf(v.request.serial, if (v.valid) v.position else 0L,
            if (v.valid) v.duration else 0L, v.viewed(), if (v.finished) 1 else 0).joinToString("\t")
        if (v.finished) visit = null
        return result
    }

    fun finishIfOwned(context: Context): Boolean {
        var current = context
        while (true) {
            if (current is LegacyMasterPlayerActivity) return current.finishOwnedPlayback()
            if (current !is ContextWrapper || current.baseContext === current) return false
            current = current.baseContext
        }
    }
}
