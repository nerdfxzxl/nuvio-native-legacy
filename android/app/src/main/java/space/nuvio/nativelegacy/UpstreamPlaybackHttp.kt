package space.nuvio.nativelegacy

import android.net.Uri
import android.util.Log
import androidx.media3.datasource.DataSource
import androidx.media3.datasource.okhttp.OkHttpDataSource
import okhttp3.Call
import okhttp3.Connection
import okhttp3.ConnectionPool
import okhttp3.Dispatcher
import okhttp3.Dns
import okhttp3.EventListener
import okhttp3.Interceptor
import okhttp3.OkHttpClient
import okhttp3.Protocol
import okhttp3.Request
import okhttp3.Response
import java.io.File
import java.net.Inet4Address
import java.net.InetAddress
import java.net.InetSocketAddress
import java.net.Proxy
import java.net.Socket
import java.util.Locale
import java.util.concurrent.ConcurrentHashMap
import java.util.concurrent.TimeUnit
import java.util.concurrent.atomic.AtomicInteger
import java.util.concurrent.atomic.AtomicLong
import java.util.concurrent.atomic.AtomicReference
import javax.net.SocketFactory

@androidx.annotation.OptIn(androidx.media3.common.util.UnstableApi::class)
internal object UpstreamPlaybackHttp {
    private const val TAG = "NvPlayer"
    private const val DEFAULT_USER_AGENT =
        "Mozilla/5.0 (Linux; Android 13; Android TV) AppleWebKit/537.36 " +
            "(KHTML, like Gecko) Chrome/120.0.0.0 Safari/537.36"
    private const val FALLBACK_USER_AGENT = "NuvioPlayer/1.0"
    private val uaFallbackHosts = ConcurrentHashMap.newKeySet<String>()

    private val pool = ConnectionPool(32, 3, TimeUnit.MINUTES)
    private val dispatcher = Dispatcher().apply {
        maxRequests = 64
        maxRequestsPerHost = 32
    }

    internal data class Snapshot(
        val calls: Long,
        val activeCalls: Int,
        val connects: Long,
        val reusedConnections: Long,
        val rangeRequests: Long,
        val contentRangeResponses: Long,
        val redirects: Long,
        val failures: Long,
        val lastStatus: Int,
        val lastProtocol: String,
        val pooledConnections: Int,
        val idleConnections: Int,
    )

    internal class Stats {
        private val calls = AtomicLong()
        private val activeCalls = AtomicInteger()
        private val connects = AtomicLong()
        private val reusedConnections = AtomicLong()
        private val rangeRequests = AtomicLong()
        private val contentRangeResponses = AtomicLong()
        private val redirects = AtomicLong()
        private val failures = AtomicLong()
        private val lastStatus = AtomicInteger()
        private val lastProtocol = AtomicReference("none")

        fun snapshot(): Snapshot = Snapshot(
            calls.get(),
            activeCalls.get().coerceAtLeast(0),
            connects.get(),
            reusedConnections.get(),
            rangeRequests.get(),
            contentRangeResponses.get(),
            redirects.get(),
            failures.get(),
            lastStatus.get(),
            lastProtocol.get(),
            pool.connectionCount(),
            pool.idleConnectionCount(),
        )

        fun listenerFactory(): EventListener.Factory = EventListener.Factory {
            object : EventListener() {
                private var connectStarted = false

                override fun callStart(call: Call) {
                    calls.incrementAndGet()
                    activeCalls.incrementAndGet()
                }

                override fun connectStart(
                    call: Call,
                    inetSocketAddress: InetSocketAddress,
                    proxy: Proxy,
                ) {
                    connectStarted = true
                    connects.incrementAndGet()
                }

                override fun connectionAcquired(call: Call, connection: Connection) {
                    if (!connectStarted) reusedConnections.incrementAndGet()
                    connectStarted = false
                    lastProtocol.set(connection.protocol().toString())
                }

                override fun requestHeadersEnd(call: Call, request: Request) {
                    if (request.header("Range") != null) rangeRequests.incrementAndGet()
                }

                override fun responseHeadersEnd(call: Call, response: Response) {
                    lastStatus.set(response.code)
                    lastProtocol.set(response.protocol.toString())
                    if (response.header("Content-Range") != null) {
                        contentRangeResponses.incrementAndGet()
                    }
                    if (response.code in 300..399 && response.code != 304) {
                        redirects.incrementAndGet()
                    }
                }

                override fun callEnd(call: Call) {
                    activeCalls.decrementAndGet()
                }

                override fun callFailed(call: Call, ioe: java.io.IOException) {
                    failures.incrementAndGet()
                    activeCalls.decrementAndGet()
                }
            }
        }
    }

    fun eligible(isPhone: Boolean, limited: Boolean, url: String): Boolean {
        if (isPhone || limited) return false
        val uri = Uri.parse(url)
        return (uri.scheme == "http" || uri.scheme == "https") &&
            ParaleloDataSource.serve(uri)
    }

    internal fun headers(values: Map<String, String>): Map<String, String> =
        values.filter { (name, value) ->
            name.isNotBlank() && value.isNotBlank() &&
                !name.equals("Range", ignoreCase = true) &&
                !name.equals("User-Agent", ignoreCase = true)
        }

    fun factory(userAgent: String?, values: Map<String, String>, stats: Stats): DataSource.Factory {
        val requestProperties = headers(values)
        val configuredAgent = userAgent?.takeIf(String::isNotBlank)
            ?: values.entries.firstOrNull { it.key.equals("User-Agent", true) }
                ?.value?.takeIf(String::isNotBlank)
            ?: DEFAULT_USER_AGENT
        val client = client.newBuilder()
            .eventListenerFactory(stats.listenerFactory())
            .build()
        return OkHttpDataSource.Factory(client).apply {
            setDefaultRequestProperties(requestProperties)
            setUserAgent(configuredAgent)
        }
    }

    private val client: OkHttpClient by lazy {
        OkHttpClient.Builder()
            .dispatcher(dispatcher)
            .connectionPool(pool)
            .dns(IPv4FirstDns)
            .socketFactory(PlaybackSocketFactory)
            .protocols(listOf(Protocol.HTTP_1_1))
            .connectTimeout(15, TimeUnit.SECONDS)
            .readTimeout(15, TimeUnit.SECONDS)
            .writeTimeout(15, TimeUnit.SECONDS)
            .followRedirects(true)
            .followSslRedirects(true)
            .retryOnConnectionFailure(true)
            .addInterceptor(UserAgentFallbackInterceptor)
            .build()
    }

    private object UserAgentFallbackInterceptor : Interceptor {
        override fun intercept(chain: Interceptor.Chain): Response {
            val request = chain.request()
            val userAgent = request.header("User-Agent")
            if (userAgent?.trim()?.startsWith("Mozilla/", ignoreCase = true) != true) {
                return chain.proceed(request)
            }
            val host = request.url.host.lowercase(Locale.ROOT)
            if (host in uaFallbackHosts) {
                val fallback = chain.proceed(withFallbackUserAgent(request))
                if (fallback.code !in UA_REJECTION_CODES) return fallback
                uaFallbackHosts.remove(host)
                fallback.close()
                return chain.proceed(request)
            }

            val response = chain.proceed(request)
            if (response.code !in UA_REJECTION_CODES) return response
            response.close()
            val fallback = chain.proceed(withFallbackUserAgent(request))
            if (fallback.isSuccessful && !isLoopbackHost(host)) {
                if (uaFallbackHosts.size >= UA_FALLBACK_HOSTS_MAX) uaFallbackHosts.clear()
                uaFallbackHosts.add(host)
            }
            return fallback
        }

        private fun withFallbackUserAgent(request: Request): Request =
            request.newBuilder().header("User-Agent", FALLBACK_USER_AGENT).build()

        private fun isLoopbackHost(host: String): Boolean =
            host == "localhost" || host == "127.0.0.1" || host == "::1"
    }

    private val UA_REJECTION_CODES = setOf(428, 403)
    private const val UA_FALLBACK_HOSTS_MAX = 64

    private object IPv4FirstDns : Dns {
        override fun lookup(hostname: String): List<InetAddress> =
            Dns.SYSTEM.lookup(hostname).sortedBy { if (it is Inet4Address) 0 else 1 }
    }

    internal object ReceiveWindow {
        private const val REQUEST_BYTES = 8 * 1024 * 1024
        private const val UNKNOWN_CEILING_MIN_GRANT = 2 * REQUEST_BYTES

        val bytes: Int by lazy {
            val granted = runCatching {
                Socket().use {
                    it.receiveBufferSize = REQUEST_BYTES
                    it.receiveBufferSize
                }
            }.getOrDefault(0)
            val ceiling = runCatching {
                File("/proc/sys/net/ipv4/tcp_rmem").readText().trim()
                    .split(Regex("\\s+")).last().toInt()
            }.getOrNull()
            val useFixedWindow = shouldRequest(granted, ceiling)
            Log.i(TAG, "[http-ab] receiveWindowGrantBytes=$granted tcpRmemMaxBytes=${ceiling ?: -1} fixedWindow=$useFixedWindow")
            if (useFixedWindow) REQUEST_BYTES else 0
        }

        internal fun shouldRequest(grantedBytes: Int, tuningCeilingBytes: Int?): Boolean =
            if (tuningCeilingBytes != null) {
                grantedBytes > tuningCeilingBytes
            } else {
                grantedBytes >= UNKNOWN_CEILING_MIN_GRANT
            }
    }

    private object PlaybackSocketFactory : SocketFactory() {
        private val delegate = SocketFactory.getDefault()

        override fun createSocket(): Socket = delegate.createSocket().configure()
        override fun createSocket(host: String?, port: Int): Socket = delegate.createSocket(host, port).configure()
        override fun createSocket(host: String?, port: Int, localHost: InetAddress?, localPort: Int): Socket =
            delegate.createSocket(host, port, localHost, localPort).configure()
        override fun createSocket(host: InetAddress?, port: Int): Socket = delegate.createSocket(host, port).configure()
        override fun createSocket(
            address: InetAddress?,
            port: Int,
            localAddress: InetAddress?,
            localPort: Int,
        ): Socket = delegate.createSocket(address, port, localAddress, localPort).configure()

        private fun Socket.configure(): Socket = apply {
            runCatching { tcpNoDelay = true }
            val requestedWindow = ReceiveWindow.bytes
            if (requestedWindow > 0) runCatching { receiveBufferSize = requestedWindow }
        }
    }
}
