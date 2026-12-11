package space.nuvio.nativelegacy

import android.net.Uri
import androidx.media3.datasource.DataSpec
import org.junit.Assert.*
import org.junit.Test
import org.junit.runner.RunWith
import org.robolectric.RobolectricTestRunner
import org.robolectric.annotation.Config
import java.io.ByteArrayInputStream
import java.net.HttpURLConnection

@RunWith(RobolectricTestRunner::class)
@Config(sdk = [34])
class TvRecoveryTest {
    @Test fun playableSamplesCanDrainASaturatedAllocator() {
        assertFalse(canStartAtBufferTarget(0, 1024, 1024))
        assertFalse(canStartAtBufferTarget(500_000, 1023, 1024))
        assertTrue(canStartAtBufferTarget(1, 1024, 1024))
        assertTrue(canStartAtBufferTarget(1_100_000, 1200, 1024))
    }

    @Test fun repeatedExtractorSeeksDownloadOnlyTheirProbes() {
        val mb = 1 shl 20
        val total = 16 * mb
        val source = ParaleloDataSource(null, emptyMap(), conexoes = 2, pedaco = mb,
            extraPrefetch = true, novaConexao = { url -> object : HttpURLConnection(url) {
                val start get() = getRequestProperty("Range").substringAfter('=').substringBefore('-').toInt()
                val end get() = minOf(total - 1, getRequestProperty("Range").substringAfter('-').toInt())
                override fun connect() {}
                override fun disconnect() {}
                override fun usingProxy() = false
                override fun getResponseCode() = 206
                override fun getContentLengthLong() = (end - start + 1).toLong()
                override fun getHeaderField(name: String?) =
                    if (name == "Content-Range") "bytes $start-$end/$total" else null
                override fun getInputStream() = ByteArrayInputStream(ByteArray(end - start + 1) { (start / mb).toByte() })
            } })
        val uri = Uri.parse("https://example.invalid/movie.mkv")
        for (position in listOf(0, 10 * mb, 0)) {
            try {
                source.open(DataSpec.Builder().setUri(uri).setPosition(position.toLong()).build())
                val sample = ByteArray(32)
                assertEquals(sample.size, source.read(sample, 0, sample.size))
                assertEquals(position / mb, sample[0].toInt())
            } finally { source.close() }
        }
        assertEquals(3L, source.stats.requests.get())
        assertEquals(3L * mb, source.stats.bytes.get())
    }

    @Test fun startupDemandDoesNotSpeculateUntilUnlocked() {
        val mb = 1 shl 20
        val total = 16 * mb
        val ready = java.util.concurrent.atomic.AtomicBoolean(false)
        val opened = java.util.concurrent.CountDownLatch(4)
        val source = ParaleloDataSource(null, emptyMap(), conexoes = 2, pedaco = mb,
            extraPrefetch = true, allowBackgroundPrefetch = { ready.get() },
            novaConexao = { url -> object : HttpURLConnection(url) {
                val start get() = getRequestProperty("Range").substringAfter('=').substringBefore('-').toInt()
                val end get() = minOf(total - 1, getRequestProperty("Range").substringAfter('-').toInt())
                override fun connect() {}
                override fun disconnect() {}
                override fun usingProxy() = false
                override fun getResponseCode() = 206
                override fun getContentLengthLong() = (end - start + 1).toLong()
                override fun getHeaderField(name: String?) =
                    if (name == "Content-Range") "bytes $start-$end/$total" else null
                override fun getInputStream(): ByteArrayInputStream {
                    opened.countDown()
                    return ByteArrayInputStream(ByteArray(end - start + 1) { (start / mb).toByte() })
                }
            } })
        try {
            source.open(DataSpec.Builder().setUri(Uri.parse("https://example.invalid/movie.mkv")).build())
            val chunk = ByteArray(mb)
            assertEquals(mb, source.read(chunk, 0, mb))
            assertEquals(mb, source.read(chunk, 0, mb))
            assertEquals(1, chunk[0].toInt())
            assertEquals(2L, source.stats.requests.get())
            assertEquals(2L * mb, source.stats.bytes.get())
            ready.set(true)
            assertEquals(mb, source.read(chunk, 0, mb))
            assertEquals(2, chunk[0].toInt())
            assertTrue(opened.await(5, java.util.concurrent.TimeUnit.SECONDS))
        } finally { source.close() }
    }
}
