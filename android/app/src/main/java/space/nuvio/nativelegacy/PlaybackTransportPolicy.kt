package space.nuvio.nativelegacy

internal enum class PlaybackTransportMode(val id: Int) {
    LEGACY(0),
    UPSTREAM_STYLE(1);

    companion object {
        fun fromId(id: Int): PlaybackTransportMode =
            entries.firstOrNull { it.id == id } ?: LEGACY
    }
}

internal data class PlaybackLoadControlSettings(
    val minBufferMs: Int,
    val maxBufferMs: Int,
    val startPlaybackMs: Int,
    val resumeAfterRebufferMs: Int,
    val prioritizeTime: Boolean,
    val bufferBytes: Int,
)

internal object PlaybackTransportPolicy {
    const val UPSTREAM_MIN_BUFFER_MS = 15_000
    const val UPSTREAM_MAX_BUFFER_MS = 45_000
    const val UPSTREAM_START_MS = 5_000
    const val UPSTREAM_REBUFFER_MS = 3_000
    const val UPSTREAM_MAX_TARGET_BYTES = 50 * 1024 * 1024

    fun effectiveMode(
        requested: PlaybackTransportMode,
        isPhone: Boolean,
        limited: Boolean,
        progressiveHttp: Boolean,
    ): PlaybackTransportMode =
        if (requested == PlaybackTransportMode.UPSTREAM_STYLE &&
            !isPhone && !limited && progressiveHttp) {
            PlaybackTransportMode.UPSTREAM_STYLE
        } else {
            PlaybackTransportMode.LEGACY
        }

    fun loadControl(
        mode: PlaybackTransportMode,
        minBufferMs: Int,
        maxBufferMs: Int,
        startPlaybackMs: Int,
        resumeAfterRebufferMs: Int,
        prioritizeTime: Boolean,
        currentBufferBytes: Int,
    ): PlaybackLoadControlSettings {
        if (mode == PlaybackTransportMode.LEGACY) {
            return PlaybackLoadControlSettings(
                minBufferMs,
                maxBufferMs,
                startPlaybackMs,
                resumeAfterRebufferMs,
                prioritizeTime,
                currentBufferBytes,
            )
        }
        return PlaybackLoadControlSettings(
            minBufferMs = UPSTREAM_MIN_BUFFER_MS,
            maxBufferMs = UPSTREAM_MAX_BUFFER_MS,
            startPlaybackMs = UPSTREAM_START_MS,
            resumeAfterRebufferMs = UPSTREAM_REBUFFER_MS,
            prioritizeTime = true,
            bufferBytes = minOf(currentBufferBytes, UPSTREAM_MAX_TARGET_BYTES),
        )
    }
}
