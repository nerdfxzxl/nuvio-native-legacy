// Adapted from NuvioMedia/NuvioTV at 9ba270d (GPL-3.0).
package space.nuvio.nativelegacy

import java.time.ZonedDateTime
import java.time.format.DateTimeFormatter
import java.util.Locale

internal object ParallelRangeRetryAfter {
    fun parseHeaderMs(
        header: String?,
        nowEpochMs: Long = System.currentTimeMillis()
    ): Long? {
        if (header.isNullOrEmpty()) return null
        header.toLongOrNull()?.let { seconds ->
            return (seconds * 1000L).coerceAtLeast(0L)
        }
        return try {
            val target = ZonedDateTime.parse(
                header,
                DateTimeFormatter.RFC_1123_DATE_TIME.withLocale(Locale.US)
            )
            (target.toInstant().toEpochMilli() - nowEpochMs).coerceAtLeast(0L)
        } catch (_: Exception) {
            null
        }
    }
}
