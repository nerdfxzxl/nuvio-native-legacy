package space.nuvio.nativelegacy

import android.net.Uri
import androidx.media3.datasource.DataSource
import androidx.media3.datasource.okhttp.OkHttpDataSource
import okhttp3.OkHttpClient
import okhttp3.Protocol
import java.util.concurrent.TimeUnit

/** Shared verified-TLS HTTP transport for Android TV playback. */
@androidx.annotation.OptIn(androidx.media3.common.util.UnstableApi::class)
internal object TvBaselineHttp {
    fun eligible(phone: Boolean, limited: Boolean, url: String): Boolean {
        if (phone || limited) return false
        val lower = url.lowercase()
        return !lower.contains(".m3u8") && !lower.contains("m3u8?") &&
            !lower.contains(".mpd") && ParaleloDataSource.serve(Uri.parse(url))
    }

    // Let Media3 generate the correct Range for each DataSpec/seek. Keep provider auth.
    internal fun headers(values: Map<String, String>): Map<String, String> =
        values.filter { (name, value) ->
            name.isNotBlank() && value.isNotBlank() && !name.equals("Range", true)
        }

    // Reuse connections across sources. Keep standard certificate verification.
    private val client by lazy {
        OkHttpClient.Builder()
            .dispatcher(okhttp3.Dispatcher().apply { maxRequests = 64; maxRequestsPerHost = 32 })
            .addInterceptor(PlaybackHttpCompatibility.userAgentFallbackInterceptor)
            .dns(IPv4FirstDns())
            .socketFactory(PlaybackSocketFactory)
            .protocols(listOf(Protocol.HTTP_1_1))
            .connectTimeout(15, TimeUnit.SECONDS)
            .readTimeout(15, TimeUnit.SECONDS)
            .writeTimeout(15, TimeUnit.SECONDS)
            .followRedirects(true)
            .followSslRedirects(true)
            .retryOnConnectionFailure(true)
            .build()
    }

    private val headerClient by lazy { PlaybackHttpCompatibility.withHttp2On403Fallback(client) }
    private const val DEFAULT_USER_AGENT = "Mozilla/5.0 (Linux; Android 13; Android TV) AppleWebKit/537.36 " +
        "(KHTML, like Gecko) Chrome/120.0.0.0 Safari/537.36"

    fun factory(userAgent: String?, props: Map<String, String>): OkHttpDataSource.Factory =
        OkHttpDataSource.Factory(if (props.isEmpty() && userAgent == null) client else headerClient).apply {
            setDefaultRequestProperties(headers(props))
            setUserAgent(userAgent ?: DEFAULT_USER_AGENT)
        }
}
