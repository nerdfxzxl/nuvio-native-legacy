package space.nuvio.nativelegacy

/**
 * Per-opening VOD guard, independent of decoder READY and native retry flags.
 * No wall clock or byte counter is reset by an in-place decoder retry.
 * Bounds active foreground wait and physical network payload before handoff.
 */
internal class StartupMediaGuard {
    private var last = -1L
    private var activeMs = 0L
    private var established = false
    fun observe(now: Long, payload: Long, ready: Boolean, active: Boolean): String? {
        if (established || ready) { established = true; return null }
        if (last >= 0 && active) activeMs += (now - last).coerceIn(0L, 1000L)
        last = if (active) now else -1L
        if (!active) return null
        return when {
            payload >= 128L * 1024L * 1024L -> "startup-payload-budget"
            activeMs >= 25_000L -> "startup-deadline"
            else -> null
        }
    }
}

internal fun canStartAtBufferTarget(bufferedUs: Long, allocatedBytes: Int, targetBytes: Int): Boolean =
    bufferedUs > 0 && allocatedBytes >= targetBytes
