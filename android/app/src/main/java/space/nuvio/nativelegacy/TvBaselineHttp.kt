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

    fun factory(userAgent: String?, props: Map<String, String>): OkHttpDataSource.Factory =
        OkHttpDataSource.Factory(client).apply {
            setDefaultRequestProperties(headers(props))
            userAgent?.let { setUserAgent(it) }
        }
}
