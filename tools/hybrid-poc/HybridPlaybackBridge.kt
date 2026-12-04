package com.nuvio.tv

import android.app.Activity
import android.content.Context
import android.content.ContextWrapper
import android.content.Intent
import android.net.Uri
import java.util.UUID
import java.util.concurrent.atomic.AtomicReference

/**
 * In-process, one-shot UI handoff. The exported upstream Activity never accepts
 * a raw URL from an Intent; only the native UI in this process can issue a token.
 */
internal object HybridPlaybackBridge {
    private const val ACTION = "com.nuvio.hybridpoc.PLAY"
    private const val EXTRA = "hybrid_request_id"
    data class Request(val id: String, val url: String, val title: String)
    private val pending = AtomicReference<Request?>(null)

    fun launch(activity: Activity, url: String, title: String): Boolean {
        if (url.length > 32768 || url.any { it.isISOControl() }) return false
        val uri = Uri.parse(url)
        if (uri.scheme?.lowercase() !in setOf("http", "https") || uri.host.isNullOrBlank()) return false
        val request = Request(UUID.randomUUID().toString(), url, title.take(512))
        pending.set(request)
        return try {
            activity.startActivity(Intent(activity, MainActivity::class.java)
                .setAction(ACTION).putExtra(EXTRA, request.id))
            true
        } catch (_: Exception) {
            pending.compareAndSet(request, null)
            false
        }
    }

    fun take(intent: Intent?): Request? {
        if (intent?.action != ACTION) return null
        val request = pending.get() ?: return null
        if (intent.getStringExtra(EXTRA) != request.id) return null
        return if (pending.compareAndSet(request, null)) request else null
    }

    fun finishIfOwned(context: Context): Boolean {
        var current: Context = context
        while (true) {
            if (current is MainActivity) return current.finishHybridPlayback()
            if (current !is ContextWrapper || current.baseContext === current) return false
            current = current.baseContext
        }
    }
}
