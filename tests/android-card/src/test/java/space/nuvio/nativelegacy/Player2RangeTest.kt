package space.nuvio.nativelegacy

import android.net.Uri
import androidx.media3.common.C
import androidx.media3.datasource.DataSpec
import androidx.media3.datasource.okhttp.OkHttpDataSource
import okhttp3.mockwebserver.Dispatcher
import okhttp3.mockwebserver.MockResponse
import okhttp3.mockwebserver.MockWebServer
import okhttp3.mockwebserver.RecordedRequest
import okio.Buffer
import okhttp3.OkHttpClient
import org.junit.Assert.*
import org.junit.Test
import org.junit.runner.RunWith
import org.robolectric.RobolectricTestRunner
import org.robolectric.annotation.Config
import java.io.ByteArrayOutputStream
import java.util.concurrent.ConcurrentLinkedQueue

@RunWith(RobolectricTestRunner::class)
@Config(sdk = [34])
class Player2RangeTest {
    @Test fun unalignedSeekPreservesProviderHeadersAndPayload() = verifyTransfer(true)
    @Test fun serverIgnoringRangeFallsBackToSerial() = verifyTransfer(false)

    @Test fun partialRequestCrossesChunkBoundary() = verifyTransfer(true, 511 * 1024, 800_001)
    @Test fun shortCacheProbeReadsOneByte() = verifyTransfer(true, 900_000, 1)
    @Test fun mismatchedProbeIsRejected() = verifyTransfer(true, malformed = true)

    private fun verifyTransfer(ranges: Boolean, start: Int = 12071, length: Int = -1,
                               malformed: Boolean = false) {
        val media = ByteArray(2 * 1024 * 1024 + 223) { ((it * 31) xor (it ushr 13)).toByte() }
        val offsets = ConcurrentLinkedQueue<Int>()
        val server = MockWebServer()
        server.dispatcher = object : Dispatcher() {
            override fun dispatch(request: RecordedRequest): MockResponse {
                if (request.getHeader("Authorization") != "fixture" || request.getHeader("X-Session") != "selected") {
                    return MockResponse().setResponseCode(403)
                }
                val range = request.getHeader("Range")?.takeIf { ranges }
                val bounds = range?.removePrefix("bytes=")?.split('-')
                val from = bounds?.first()?.toInt() ?: 0
                val end = minOf(media.lastIndex, bounds?.last()?.toIntOrNull() ?: media.lastIndex)
                offsets.add(from)
                val advertised = if (malformed) from + 1 else from
                val response = MockResponse().setResponseCode(if (range == null) 200 else 206)
                if (range != null) response.setHeader("Content-Range", "bytes $advertised-$end/${media.size}")
                return response.setBody(Buffer().write(media, from, end - from + 1))
            }
        }
        server.start()
        val allocator = ParallelRangeDataSource.allocateChunk
        ParallelRangeDataSource.allocateChunk = { null } // Host uses the shipping heap fallback.
        val http = OkHttpDataSource.Factory(OkHttpClient()).setDefaultRequestProperties(mapOf("Authorization" to "fixture"))
        val source = ParallelRangeDataSource.Factory(http, 2, 512L * 1024).createDataSource()
        try {
            val spec = DataSpec.Builder().setUri(Uri.parse(server.url("/movie").toString()))
                .setPosition(start.toLong()).setLength(length.toLong()).setHttpRequestHeaders(mapOf("X-Session" to "selected")).build()
            if (malformed) {
                assertThrows(java.io.IOException::class.java) { source.open(spec) }
                return
            }
            val end = if (length >= 0) start + length else media.size
            assertEquals((end - start).toLong(), source.open(spec))
            val result = ByteArrayOutputStream()
            val buffer = ByteArray(7997)
            while (true) {
                val count = source.read(buffer, 0, buffer.size)
                if (count == C.RESULT_END_OF_INPUT) break
                assertTrue(count > 0)
                result.write(buffer, 0, count)
            }
            assertArrayEquals(media.copyOfRange(start, end), result.toByteArray())
            if (ranges && length < 0) assertTrue(offsets.distinct().size > 2)
        } finally {
            source.close()
            ParallelRangeDataSource.allocateChunk = allocator
            server.shutdown()
        }
    }
}
