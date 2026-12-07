package space.nuvio.nativelegacy

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test

class PlaybackTransportPolicyTest {
    @Test
    fun legacyModePreservesTheExistingLoadControlInputs() {
        assertEquals(
            PlaybackLoadControlSettings(50_000, 75_000, 2_500, 5_000, false, 96 shl 20),
            PlaybackTransportPolicy.loadControl(
                PlaybackTransportMode.LEGACY, 50_000, 75_000, 2_500, 5_000, false, 96 shl 20,
            ),
        )
    }

    @Test
    fun upstreamModeUsesOfficialTimeThresholdsWithoutGrowingTheByteBudget() {
        val settings = PlaybackTransportPolicy.loadControl(
            PlaybackTransportMode.UPSTREAM_STYLE, 50_000, 150_000, 2_500, 5_000, false, 96 shl 20,
        )
        assertEquals(15_000, settings.minBufferMs)
        assertEquals(45_000, settings.maxBufferMs)
        assertEquals(5_000, settings.startPlaybackMs)
        assertEquals(3_000, settings.resumeAfterRebufferMs)
        assertTrue(settings.prioritizeTime)
        assertEquals(50 shl 20, settings.bufferBytes)
        assertTrue(settings.bufferBytes <= 96 shl 20)
    }

    @Test
    fun upstreamSelectionIsRestrictedToTvProgressiveHttp() {
        val requested = PlaybackTransportMode.UPSTREAM_STYLE
        assertEquals(
            PlaybackTransportMode.UPSTREAM_STYLE,
            PlaybackTransportPolicy.effectiveMode(requested, false, false, true),
        )
        assertEquals(
            PlaybackTransportMode.LEGACY,
            PlaybackTransportPolicy.effectiveMode(requested, true, false, true),
        )
        assertEquals(
            PlaybackTransportMode.LEGACY,
            PlaybackTransportPolicy.effectiveMode(requested, false, true, true),
        )
        assertEquals(
            PlaybackTransportMode.LEGACY,
            PlaybackTransportPolicy.effectiveMode(requested, false, false, false),
        )
    }

    @Test
    fun invalidSavedModeFallsBackToLegacy() {
        assertEquals(PlaybackTransportMode.LEGACY, PlaybackTransportMode.fromId(-1))
        assertEquals(PlaybackTransportMode.LEGACY, PlaybackTransportMode.fromId(99))
        assertFalse(PlaybackTransportMode.fromId(0) == PlaybackTransportMode.UPSTREAM_STYLE)
    }
}
