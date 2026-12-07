package space.nuvio.nativelegacy

internal enum class PlaybackFailureRenderer {
    NONE,
    AUDIO,
    VIDEO,
    OTHER,
}

internal enum class PlaybackFailureStage(val label: String) {
    SOURCE("source"),
    AUDIO_RENDERER("audio-renderer"),
    VIDEO_RENDERER("video-renderer"),
    OTHER_RENDERER("other-renderer"),
    SOURCE_OR_EXTRACTOR("source-or-extractor"),
    TRACK_SELECTION("track-selection"),
    FIRST_FRAME("first-frame"),
    ACTIVE_PLAYBACK("active-playback"),
}

internal object PlaybackFailureDiagnostics {
    fun stage(
        sourceError: Boolean,
        renderer: PlaybackFailureRenderer,
        hasTracks: Boolean,
        tracksReady: Boolean,
        firstFrameRendered: Boolean,
    ): PlaybackFailureStage = when {
        sourceError -> PlaybackFailureStage.SOURCE
        renderer == PlaybackFailureRenderer.AUDIO -> PlaybackFailureStage.AUDIO_RENDERER
        renderer == PlaybackFailureRenderer.VIDEO -> PlaybackFailureStage.VIDEO_RENDERER
        renderer == PlaybackFailureRenderer.OTHER -> PlaybackFailureStage.OTHER_RENDERER
        !hasTracks -> PlaybackFailureStage.SOURCE_OR_EXTRACTOR
        !tracksReady -> PlaybackFailureStage.TRACK_SELECTION
        !firstFrameRendered -> PlaybackFailureStage.FIRST_FRAME
        else -> PlaybackFailureStage.ACTIVE_PLAYBACK
    }
}
