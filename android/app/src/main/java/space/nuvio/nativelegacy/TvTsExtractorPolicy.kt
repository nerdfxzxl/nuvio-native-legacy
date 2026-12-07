package space.nuvio.nativelegacy

import androidx.media3.extractor.ts.DefaultTsPayloadReaderFactory
import androidx.media3.extractor.ts.TsExtractor

internal data class TvTsExtractorConfig(val flags: Int, val timestampSearchBytes: Int)

internal object TvTsExtractorPolicy {
    private const val TIMESTAMP_SEARCH_PACKETS = 1500

    fun forPhone(phone: Boolean): TvTsExtractorConfig? {
        if (phone) return null
        return TvTsExtractorConfig(
            flags = DefaultTsPayloadReaderFactory.FLAG_ENABLE_HDMV_DTS_AUDIO_STREAMS,
            timestampSearchBytes = TIMESTAMP_SEARCH_PACKETS * TsExtractor.TS_PACKET_SIZE,
        )
    }
}
