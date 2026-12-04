package space.nuvio.nativelegacy

import org.junit.Assert.*
import org.junit.Test
import org.junit.runner.RunWith
import org.robolectric.RobolectricTestRunner
import org.robolectric.annotation.Config

@RunWith(RobolectricTestRunner::class)
@Config(sdk = [34])
class TvBaselineHttpTest {
    @Test fun onlyTvProgressiveHttpUsesBaseline() {
        val url = "https://example.invalid/movie.mkv"
        assertTrue(TvBaselineHttp.eligible(false, false, url))
        assertFalse(TvBaselineHttp.eligible(true, false, url))
        assertFalse(TvBaselineHttp.eligible(false, true, url))
        assertFalse(TvBaselineHttp.eligible(false, false, "https://example.invalid/playlist.m3u8"))
        assertFalse(TvBaselineHttp.eligible(false, false, "https://example.invalid/manifest.mpd"))
        assertFalse(TvBaselineHttp.eligible(false, false, "file:///movie.mkv"))
    }

    @Test fun keepProviderHeadersButLetMedia3OwnRange() {
        assertEquals(mapOf("Authorization" to "fixture", "Referer" to "https://example.invalid"),
            TvBaselineHttp.headers(mapOf("Authorization" to "fixture",
                "Referer" to "https://example.invalid", "rAnGe" to "bytes=0-1", "Empty" to "")))
    }
}
