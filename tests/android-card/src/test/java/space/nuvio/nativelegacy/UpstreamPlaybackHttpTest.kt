package space.nuvio.nativelegacy

import android.net.Uri
import androidx.media3.common.C
import androidx.media3.datasource.DataSource
import androidx.media3.datasource.DataSpec
import okhttp3.mockwebserver.MockResponse
import okhttp3.mockwebserver.MockWebServer
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test
import org.junit.runner.RunWith
import org.robolectric.RobolectricTestRunner
import org.robolectric.annotation.Config
import java.io.ByteArrayOutputStream
import java.net.URL

@RunWith(RobolectricTestRunner::class)
@Config(sdk = [34])
class UpstreamPlaybackHttpTest {
    @Test
    fun media3OwnsRangesAndProviderHeadersSurviveRedirects() {
        val server = MockWebServer()
        server.start()
        try {
            server.enqueue(MockResponse().setResponseCode(302).setHeader("Location", "/media"))
            server.enqueue(
                MockResponse().setResponseCode(206)
                    .setHeader("Content-Range", "bytes 2-4/10")
                    .setBody("cde"),
            )
            val stats = UpstreamPlaybackHttp.Stats()
            val factory = UpstreamPlaybackHttp.factory(
                "FixturePlayer/1",
                mapOf("Authorization" to "fixture-secret", "Range" to "bytes=0-1"),
                stats,
            )
            val spec = DataSpec.Builder()
                .setUri(Uri.parse(server.url("/start").toString()))
                .setPosition(2)
                .setLength(3)
                .build()

            assertEquals("cde", read(factory, spec))
            val redirect = server.takeRequest()
            val media = server.takeRequest()
            for (request in listOf(redirect, media)) {
                assertEquals("bytes=2-4", request.getHeader("Range"))
                assertEquals("fixture-secret", request.getHeader("Authorization"))
                assertEquals("FixturePlayer/1", request.getHeader("User-Agent"))
            }
            val snapshot = stats.snapshot()
            assertEquals(1L, snapshot.redirects)
            assertEquals(2L, snapshot.rangeRequests)
            assertEquals(1L, snapshot.contentRangeResponses)
            assertEquals(206, snapshot.lastStatus)
            assertEquals("http/1.1", snapshot.lastProtocol)
        } finally {
            server.shutdown()
        }
    }

    @Test
    fun browserUserAgentRejectionGetsOneOfficialStyleFallbackRetry() {
        val server = MockWebServer()
        server.start()
        try {
            server.enqueue(MockResponse().setResponseCode(403))
            server.enqueue(MockResponse().setResponseCode(200).setBody("payload"))
            val factory = UpstreamPlaybackHttp.factory(
                "Mozilla/5.0 (Android TV) Chrome/120.0",
                mapOf("Authorization" to "fixture-secret"),
                UpstreamPlaybackHttp.Stats(),
            )
            val spec = DataSpec(Uri.parse(server.url("/media").toString()))

            assertEquals("payload", read(factory, spec))
            val rejected = server.takeRequest()
            val retried = server.takeRequest()
            assertEquals("Mozilla/5.0 (Android TV) Chrome/120.0", rejected.getHeader("User-Agent"))
            assertEquals("NuvioPlayer/1.0", retried.getHeader("User-Agent"))
            assertEquals("fixture-secret", retried.getHeader("Authorization"))
        } finally {
            server.shutdown()
        }
    }

    @Test
    fun sharedClientReusesAnIdleConnectionForTheNextSource() {
        val server = MockWebServer()
        server.start()
        try {
            repeat(2) {
                server.enqueue(MockResponse().setResponseCode(200).setBody("payload"))
            }
            val stats = UpstreamPlaybackHttp.Stats()
            val spec = DataSpec(Uri.parse(server.url("/media").toString()))
            repeat(2) {
                assertEquals("payload", read(
                    UpstreamPlaybackHttp.factory(null, emptyMap(), stats), spec,
                ))
            }
            assertTrue(stats.snapshot().connects >= 1L)
            assertTrue(stats.snapshot().reusedConnections >= 1L)
            assertEquals(2L, stats.snapshot().calls)
        } finally {
            server.shutdown()
        }
    }

    @Test
    fun serialTransferCounterReportsPayloadAndOnlySanitizedOrigin() {
        val server = MockWebServer()
        server.start()
        try {
            server.enqueue(MockResponse().setResponseCode(200).setBody("payload"))
            val meter = PassivoMedidor({ 0L }, { 0L }, { 1L }) {}
            val token = meter.sessao(7)
            val counter = HttpTransferCounter(meter).apply { bind(token) }
            val spec = DataSpec(Uri.parse(server.url("/signed/path?token=fixture").toString()))
            val payload = read(
                counter.medir(UpstreamPlaybackHttp.factory(null, emptyMap(), UpstreamPlaybackHttp.Stats())),
                spec,
            )
            assertEquals("payload", payload)
            val snapshot = counter.snapshot()
            assertEquals(7L, snapshot.bytes)
            assertEquals(0, snapshot.activeTransfers)
            assertEquals(1L, snapshot.requests)
            val expected = server.url("/").toUrl()
            val origin = URL(snapshot.origin!!)
            assertEquals(expected.host, origin.host)
            assertEquals(server.port, origin.port)
            assertFalse(snapshot.origin!!.contains("/signed"))
            assertFalse(snapshot.origin!!.contains("token"))
        } finally {
            server.shutdown()
        }
    }

    @Test
    fun modeEligibilityAndReceiveWindowStayConservative() {
        assertTrue(UpstreamPlaybackHttp.eligible(false, false, "https://example.invalid/video.mkv"))
        assertFalse(UpstreamPlaybackHttp.eligible(true, false, "https://example.invalid/video.mkv"))
        assertFalse(UpstreamPlaybackHttp.eligible(false, true, "https://example.invalid/video.mkv"))
        assertFalse(UpstreamPlaybackHttp.eligible(false, false, "https://example.invalid/list.m3u8"))
        assertTrue(UpstreamPlaybackHttp.eligible(
            false, false, "https://example.invalid/video.mkv?signature=list.m3u8",
        ))
        assertFalse(UpstreamPlaybackHttp.eligible(false, false, "file:///video.mkv"))

        assertTrue(UpstreamPlaybackHttp.ReceiveWindow.shouldRequest(9, 8))
        assertFalse(UpstreamPlaybackHttp.ReceiveWindow.shouldRequest(8, 8))
        assertTrue(UpstreamPlaybackHttp.ReceiveWindow.shouldRequest(16 shl 20, null))
        assertFalse(UpstreamPlaybackHttp.ReceiveWindow.shouldRequest((16 shl 20) - 1, null))
    }

    @Test
    fun mediaRangeHeaderIsNotCopiedFromProviderProperties() {
        assertEquals(
            mapOf("Authorization" to "fixture"),
            UpstreamPlaybackHttp.headers(
                mapOf("Authorization" to "fixture", "rAnGe" to "bytes=0-1", "Empty" to ""),
            ),
        )
    }

    private fun read(factory: DataSource.Factory, spec: DataSpec): String {
        val source = factory.createDataSource()
        val bytes = ByteArrayOutputStream()
        val chunk = ByteArray(8)
        try {
            source.open(spec)
            while (true) {
                val count = source.read(chunk, 0, chunk.size)
                if (count == C.RESULT_END_OF_INPUT) break
                bytes.write(chunk, 0, count)
            }
        } finally {
            source.close()
        }
        return bytes.toString(Charsets.UTF_8.name())
    }
}
