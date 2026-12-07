package space.nuvio.nativelegacy

import androidx.media3.common.C
import androidx.media3.datasource.DataSource
import androidx.media3.datasource.DataSpec
import androidx.media3.datasource.TransferListener
import java.net.URL
import java.util.concurrent.atomic.AtomicBoolean
import java.util.concurrent.atomic.AtomicInteger
import java.util.concurrent.atomic.AtomicLong
import java.util.concurrent.atomic.AtomicReference

internal class HttpTransferCounter(private val medidor: PassivoMedidor) {
    data class Snapshot(
        val activeTransfers: Int,
        val requests: Long,
        val rangeRequests: Long,
        val bytes: Long,
        val origin: String?,
    )

    private val lidos = AtomicLong()
    private val redeAberta = AtomicBoolean(false)
    private val ativos = AtomicInteger()
    private val pedidos = AtomicLong()
    private val pedidosRange = AtomicLong()
    private val origemAtual = AtomicReference<String?>()
    private val cacheOrigem = AtomicReference<Pair<String, String?>?>()
    @Volatile private var tokenMedidor = 0L

    fun bind(token: Long) {
        tokenMedidor = token
    }

    private fun origem(source: DataSource): String? {
        val uri = source.uri?.toString() ?: return null
        cacheOrigem.get()?.takeIf { it.first == uri }?.let { return it.second }
        val origin = PassivoMedidor.origemDe(runCatching { URL(uri) }.getOrNull())
        cacheOrigem.set(uri to origin)
        return origin
    }

    val listener = object : TransferListener {
        override fun onTransferInitializing(source: DataSource, dataSpec: DataSpec, isNetwork: Boolean) {}

        override fun onTransferStart(source: DataSource, dataSpec: DataSpec, isNetwork: Boolean) {
            if (isNetwork && source !is ParaleloDataSource) {
                redeAberta.set(true)
                ativos.incrementAndGet()
                pedidos.incrementAndGet()
                if (dataSpec.position > 0 || dataSpec.length != C.LENGTH_UNSET.toLong()) {
                    pedidosRange.incrementAndGet()
                }
                origem(source)?.let(origemAtual::set)
                medidor.inicio(tokenMedidor)
            }
        }

        override fun onBytesTransferred(
            source: DataSource,
            dataSpec: DataSpec,
            isNetwork: Boolean,
            bytesTransferred: Int,
        ) {
            if (isNetwork && source !is ParaleloDataSource && bytesTransferred > 0) {
                redeAberta.set(true)
                lidos.addAndGet(bytesTransferred.toLong())
                val origin = origem(source)
                origin?.let(origemAtual::set)
                medidor.bytes(tokenMedidor, origin, bytesTransferred)
            }
        }

        override fun onTransferEnd(source: DataSource, dataSpec: DataSpec, isNetwork: Boolean) {
            if (isNetwork && source !is ParaleloDataSource) {
                ativos.updateAndGet { (it - 1).coerceAtLeast(0) }
                medidor.fim(tokenMedidor)
            }
        }
    }

    fun bytes(): Long = if (redeAberta.get()) lidos.get() else -1L

    fun snapshot(): Snapshot = Snapshot(
        activeTransfers = ativos.get().coerceAtLeast(0),
        requests = pedidos.get(),
        rangeRequests = pedidosRange.get(),
        bytes = lidos.get(),
        origin = origemAtual.get(),
    )

    fun medir(factory: DataSource.Factory): DataSource.Factory = object : DataSource.Factory {
        override fun createDataSource(): DataSource =
            factory.createDataSource().also { it.addTransferListener(listener) }
    }
}
