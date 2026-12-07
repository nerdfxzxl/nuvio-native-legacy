package space.nuvio.nativelegacy

import androidx.media3.extractor.ts.DefaultTsPayloadReaderFactory
import androidx.media3.extractor.ts.TsExtractor
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Test

class PlaybackRecoveryPolicyTest {
    @Test
    fun keepsPhoneTsExtractorDefaults() {
        assertNull(TvTsExtractorPolicy.forPhone(phone = true))
    }

    @Test
    fun enablesHdMvDtsAndBoundedTimestampSearchOnTv() {
        val config = TvTsExtractorPolicy.forPhone(phone = false)!!
        assertEquals(DefaultTsPayloadReaderFactory.FLAG_ENABLE_HDMV_DTS_AUDIO_STREAMS, config.flags)
        assertEquals(1500 * TsExtractor.TS_PACKET_SIZE, config.timestampSearchBytes)
    }

    @Test
    fun classifiesSourceAndRendererFailuresBeforePlaybackProgress() {
        assertEquals(
            PlaybackFailureStage.SOURCE,
            PlaybackFailureDiagnostics.stage(
                sourceError = true,
                renderer = PlaybackFailureRenderer.VIDEO,
                hasTracks = true,
                tracksReady = true,
                firstFrameRendered = true,
            ),
        )
        assertEquals(
            PlaybackFailureStage.VIDEO_RENDERER,
            PlaybackFailureDiagnostics.stage(
                sourceError = false,
                renderer = PlaybackFailureRenderer.VIDEO,
                hasTracks = true,
                tracksReady = true,
                firstFrameRendered = false,
            ),
        )
        assertEquals(
            PlaybackFailureStage.SOURCE_OR_EXTRACTOR,
            PlaybackFailureDiagnostics.stage(
                sourceError = false,
                renderer = PlaybackFailureRenderer.NONE,
                hasTracks = false,
                tracksReady = false,
                firstFrameRendered = false,
            ),
        )
    }

    @Test
    fun distinguishesTrackSelectionFirstFrameAndActivePlayback() {
        assertEquals(
            PlaybackFailureStage.TRACK_SELECTION,
            PlaybackFailureDiagnostics.stage(false, PlaybackFailureRenderer.NONE, true, false, false),
        )
        assertEquals(
            PlaybackFailureStage.FIRST_FRAME,
            PlaybackFailureDiagnostics.stage(false, PlaybackFailureRenderer.NONE, true, true, false),
        )
        assertEquals(
            PlaybackFailureStage.ACTIVE_PLAYBACK,
            PlaybackFailureDiagnostics.stage(false, PlaybackFailureRenderer.NONE, true, true, true),
        )
    }
}
