package space.nuvio.nativelegacy

import androidx.media3.common.C
import androidx.media3.datasource.DataSpec
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test
import java.io.ByteArrayInputStream
import java.io.IOException
import java.io.InputStream
import java.io.InterruptedIOException
import java.util.concurrent.atomic.AtomicReference
import java.net.HttpURLConnection
import java.net.SocketTimeoutException
import java.net.URL
import java.util.concurrent.CountDownLatch
import java.util.concurrent.TimeUnit
import java.util.concurrent.atomic.AtomicBoolean
import java.util.concurrent.atomic.AtomicInteger

class ParaleloDataSourceTest {
    private open class ConexaoFalsa(url: URL) : HttpURLConnection(url) {
        val desconectou = AtomicBoolean()
        override fun connect() = Unit
        override fun usingProxy(): Boolean = false
        override fun disconnect() { desconectou.set(true) }
        override fun getInputStream(): InputStream = ByteArrayInputStream(byteArrayOf(1))
        override fun getResponseCode(): Int = HTTP_OK
        override fun getResponseMessage(): String = "OK"
    }

    // Responde 206 honrando o Range pedido: devolve exatamente os bytes da
    // janela, como um servidor de Range de verdade.
    private open class ConexaoFaixa(url: URL, private val total: Long) : ConexaoFalsa(url) {
        private val pedidos = HashMap<String, String>()
        override fun setRequestProperty(key: String?, value: String?) {
            if (key != null && value != null) pedidos[key] = value
        }
        override fun getRequestProperty(key: String?): String? = pedidos[key]
        // Range invalido (ultimo < primeiro) e 416, como um servidor de verdade.
        override fun getResponseCode(): Int =
            if (fim() < ini()) HTTP_REQ_TOO_LONG else HTTP_PARTIAL
        override fun getContentLengthLong(): Long = fim() - ini() + 1
        override fun getHeaderField(name: String?): String? =
            when (name) {
                "Content-Range" -> "bytes ${ini()}-${fim()}/$total"
                "ETag" -> "\"release-A\""
                else -> null
            }
        override fun getInputStream(): InputStream =
            ByteArrayInputStream(ByteArray((fim() - ini() + 1).toInt()))
        private fun ini(): Long = faixa().first
        private fun fim(): Long = faixa().second
        private fun faixa(): Pair<Long, Long> {
            val corpo = (pedidos["Range"] ?: "bytes=0-").removePrefix("bytes=")
            val ini = corpo.substringBefore('-').toLong()
            val fim = corpo.substringAfter('-', "")
            return if (fim.isEmpty()) ini to (total - 1) else ini to minOf(fim.toLong(), total - 1)
        }
    }

    @Test fun ignoredRangeConsumesExactPrefixAndStopsAtRequestedEnd() {
        val data = ByteArray(120) { it.toByte() }
        val source = ParaleloDataSource(null, emptyMap(), novaConexao = { url ->
            object : ConexaoFalsa(url) {
                override fun getContentLengthLong() = data.size.toLong()
                override fun getInputStream() = object : ByteArrayInputStream(data) {
                    override fun skip(n: Long) = 0L
                    override fun read(b: ByteArray, off: Int, len: Int) = super.read(b, off, minOf(3, len))
                }
            }
        })
        try {
            val spec = DataSpec.Builder().setUri("https://example.invalid/f").setPosition(91).setLength(5).build()
            assertEquals(5L, source.open(spec))
            val out = ByteArray(10)
            assertEquals(3, source.read(out, 0, 10))
            assertEquals(2, source.read(out, 3, 7))
            assertEquals(-1, source.read(out, 5, 5))
            assertEquals(data.slice(91..95), out.take(5))
            assertEquals(96L, source.stats.bytes.get())
        } finally { source.close() }
    }

    @Test fun misplaced206ForcesFullBodyBeforeReturningAnyBytes() {
        val opened = AtomicInteger()
        val source = ParaleloDataSource(null, emptyMap(), novaConexao = { url ->
            if (opened.incrementAndGet() == 1) object : ConexaoFaixa(url, 100) {
                override fun getHeaderField(name: String?): String? =
                    if (name == "Content-Range") "bytes 0-4/100" else super.getHeaderField(name)
            } else object : ConexaoFalsa(url) {
                override fun getContentLengthLong() = 100L
                override fun getInputStream() = ByteArrayInputStream(ByteArray(100) { it.toByte() })
            }
        })
        try {
            val spec = DataSpec.Builder().setUri("https://example.invalid/f").setPosition(60).setLength(5).build()
            assertEquals(5L, source.open(spec))
            val out = ByteArray(10)
            assertEquals(5, source.read(out, 0, 10))
            assertEquals((60..64).map { it.toByte() }, out.take(5))
            assertEquals(2, opened.get())
        } finally { source.close() }
    }

    @Test fun stalledRangeSupportFallsBackAtFirstUnreadByte() {
        val total = 1024L * 1024 * 3
        val file = ByteArray(total.toInt()) { (it % 193).toByte() }
        val opens = AtomicInteger()
        val source = ParaleloDataSource(null, emptyMap(), conexoes = 2, pedaco = 256 * 1024,
            novaConexao = { url ->
                if (opens.incrementAndGet() == 1) object : ConexaoFaixa(url, total) {
                    override fun getInputStream() = ByteArrayInputStream(file, 0, 1024 * 1024)
                } else object : ConexaoFalsa(url) {
                    override fun getHeaderField(name: String?): String? =
                        if (name == "ETag") "\"release-A\"" else null
                    override fun getContentLengthLong() = total
                    override fun getInputStream() = ByteArrayInputStream(file)
                }
            })
        try {
            source.open(DataSpec.Builder().setUri("https://example.invalid/f").build())
            val out = ByteArray(file.size)
            var offset = 0
            while (offset < out.size) {
                val n = source.read(out, offset, minOf(8192, out.size - offset))
                assertTrue(n > 0)
                offset += n
            }
            assertTrue(file.contentEquals(out))
            assertEquals(-1, source.read(out, 0, 1))
        } finally { source.close() }
    }

    @Test fun shortSerialBodyRaisesEof() {
        val source = ParaleloDataSource(null, emptyMap(), novaConexao = { url ->
            object : ConexaoFalsa(url) { override fun getContentLengthLong() = 20L }
        })
        try {
            source.open(DataSpec.Builder().setUri("https://example.invalid/f").build())
            val out = ByteArray(20)
            assertEquals(1, source.read(out, 0, 20))
            try {
                source.read(out, 0, 20)
                throw AssertionError("accepted a partial representation")
            } catch (_: java.io.EOFException) {}
        } finally { source.close() }
    }

    @Test fun aberturaInicialRepeteFalhaDeConexaoComBackoffLimitado() {
        val aberturas = AtomicInteger()
        val conexoes = ArrayList<ConexaoFalsa>()
        val esperas = ArrayList<Long>()
        val fonte = ParaleloDataSource(null, emptyMap(),
            novaConexao = { url ->
                val tentativa = aberturas.incrementAndGet()
                val c = if (tentativa < 3) object : ConexaoFalsa(url) {
                    override fun getResponseCode(): Int = throw IOException("sem rota")
                } else ConexaoFalsa(url)
                conexoes += c
                c
            },
            dormir = { esperas += it })

        fonte.conectarComRetry(URL("https://example.invalid/video.mkv"), 0, 1023)
        fonte.close()

        assertEquals(3, aberturas.get())
        assertEquals(listOf(250L, 750L), esperas)
        assertTrue(conexoes.take(2).all { it.desconectou.get() })
    }

    @Test fun timeoutDeSocketTambemRecebeTresTentativas() {
        val aberturas = AtomicInteger()
        val esperas = ArrayList<Long>()
        val fonte = ParaleloDataSource(null, emptyMap(),
            novaConexao = { url ->
                object : ConexaoFalsa(url) {
                    override fun getResponseCode(): Int {
                        aberturas.incrementAndGet()
                        throw SocketTimeoutException("timeout")
                    }
                }
            },
            dormir = { esperas += it })

        try {
            fonte.conectarComRetry(URL("https://example.invalid/video.mkv"), 0, 1023)
        } catch (e: FalhaDownloadParalelo) {
            assertTrue(e.cause is SocketTimeoutException)
        }
        finally { fonte.close() }

        assertEquals(3, aberturas.get())
        assertEquals(listOf(250L, 750L), esperas)
    }

    @Test fun closeNaoDevolveCabecalhoObsoleto() {
        lateinit var fonte: ParaleloDataSource
        fonte = ParaleloDataSource(null, emptyMap(), novaConexao = { url ->
            object : ConexaoFalsa(url) {
                override fun getResponseCode(): Int { fonte.close(); return HTTP_OK }
            }
        }, dormir = { throw AssertionError("cancelamento nao deve repetir") })
        try {
            fonte.conectarComRetry(URL("https://example.invalid/video.mkv"), 0, 3)
            throw AssertionError("devolveu conexao depois de close")
        } catch (_: InterruptedIOException) {} finally { fonte.close() }
    }

    @Test fun closeCancelaLeituraUnicaMesmoSeSocketDevolverBytes() {
        val fonte = ParaleloDataSource(null, emptyMap())
        val entrada = ParaleloDataSource::class.java.getDeclaredField("unicaIn")
        entrada.isAccessible = true
        fonte.stats.conexoes.incrementAndGet()
        entrada.set(fonte, object : InputStream() {
            override fun read(): Int { fonte.close(); return 1 }
        })
        try {
            fonte.read(ByteArray(1), 0, 1)
            throw AssertionError("entregou bytes depois de close")
        } catch (_: InterruptedIOException) {} finally { fonte.close() }
        assertEquals(0, fonte.stats.conexoes.get())
    }

    @Test fun pedacoRepeteConnectEDesconectaAntesDoBackoff() {
        val aberturas = AtomicInteger()
        val conexoes = ArrayList<ConexaoFalsa>()
        val esperas = ArrayList<Long>()
        lateinit var fonte: ParaleloDataSource
        fonte = ParaleloDataSource(null, emptyMap(), novaConexao = { url ->
            val tentativa = aberturas.incrementAndGet()
            val c = object : ConexaoFalsa(url) {
                override fun getResponseCode(): Int =
                    if (tentativa < 3) throw IOException("sem rota") else HTTP_PARTIAL
                override fun getInputStream(): InputStream = ByteArrayInputStream(byteArrayOf(1, 2, 3, 4))
                override fun getHeaderField(name: String?): String? =
                    if (name == "Content-Range") "bytes 0-3/4" else null
                override fun getContentLengthLong(): Long = 4
            }
            conexoes += c
            c
        }, dormir = {
            assertTrue(conexoes.last().desconectou.get())
            assertEquals(0, fonte.stats.conexoes.get())
            esperas += it
        })
        ParaleloDataSource::class.java.getDeclaredField("total").apply { isAccessible = true }.setLong(fonte, 4L)
        val baixar = ParaleloDataSource::class.java.getDeclaredMethod("baixar",
            URL::class.java, Long::class.javaPrimitiveType, Long::class.javaPrimitiveType)
        baixar.isAccessible = true
        try {
            val dados = baixar.invoke(fonte, URL("https://example.invalid/video.mkv"), 0L, 3L) as ByteArray
            assertEquals(listOf<Byte>(1, 2, 3, 4), dados.toList())
        } finally { fonte.close() }
        assertEquals(3, aberturas.get())
        assertEquals(listOf(250L, 750L), esperas)
        assertTrue(conexoes.all { it.desconectou.get() })
        assertEquals(0, fonte.stats.conexoes.get())
    }

    @Test fun janelaPequenaUsaConexaoUnicaSemPool() {
        // Buraco pequeno do seek-cache: 2 bytes num arquivo de 24 GB. Sobra da
        // regressao do paralelo: o reopen em offset-2 com 0 MB restante.
        val aberturas = AtomicInteger()
        val fonte = ParaleloDataSource(null, emptyMap(), novaConexao = { url ->
            aberturas.incrementAndGet()
            ConexaoFaixa(url, 24891962527L)
        }, dormir = { throw AssertionError("janela pequena nao deve esperar retry") })
        val exec = ParaleloDataSource::class.java.getDeclaredField("exec")
        exec.isAccessible = true
        val pos = 613230488L
        val len = fonte.open(DataSpec.Builder()
            .setUri(android.net.Uri.parse("https://example.invalid/video.mkv"))
            .setPosition(pos)
            .setLength(2L)
            .build())
        assertEquals(2L, len)
        assertEquals(1, aberturas.get())      // uma conexao, nenhum reopen
        assertEquals(null, exec.get(fonte))   // sem pool
        val buf = ByteArray(2)
        assertEquals(2, fonte.read(buf, 0, 2))
        assertEquals(0, buf[0].toInt() and 0xFF)
        assertEquals(C.RESULT_END_OF_INPUT.toLong(), fonte.read(buf, 0, 2).toLong())
        fonte.close()
    }

    @Test fun janelaMediaMaiorQueASondaServeAJanelaInteira() {
        // 3 MB pedidos: acima da sonda (1 MB), abaixo do limiar do pool. A
        // conexao unica nao pode herdar o teto da sonda e acabar aos 1 MB.
        val fonte = ParaleloDataSource(null, emptyMap(), novaConexao = { url ->
            ConexaoFaixa(url, 24891962527L)
        }, dormir = { throw AssertionError("conexao viva nao deve esperar retry") })
        val janela = 3L shl 20
        val len = fonte.open(DataSpec.Builder()
            .setUri(android.net.Uri.parse("https://example.invalid/video.mkv"))
            .setPosition(1000L)
            .setLength(janela)
            .build())
        assertEquals(janela, len)
        val buf = ByteArray(1 shl 16)
        var lidos = 0L
        while (true) {
            val n = fonte.read(buf, 0, buf.size)
            if (n == C.RESULT_END_OF_INPUT) break
            lidos += n
        }
        fonte.close()
        assertEquals(janela, lidos)
    }

    @Test fun buracoGrandeNaoBaixaTudoNaSonda() {
        // Seek para tras sobre 200 MB sem cache: a sonda fica em PRIMEIRO, o
        // resto vai pelo pool, nunca um ByteArray de 200 MB na thread de quem abriu.
        val conexoes = java.util.Collections.synchronizedList(ArrayList<ConexaoFaixa>())
        val fonte = ParaleloDataSource(null, emptyMap(), novaConexao = { url ->
            ConexaoFaixa(url, 24891962527L).also { conexoes += it }
        }, dormir = { throw AssertionError("conexao viva nao deve esperar retry") })
        try {
            val len = fonte.open(DataSpec.Builder()
                .setUri(android.net.Uri.parse("https://example.invalid/video.mkv"))
                .setPosition(0L)
                .setLength(200L shl 20)
                .build())
            assertEquals(200L shl 20, len)
            assertEquals("bytes=0-${(1 shl 20) - 1}", conexoes[0].getRequestProperty("Range"))
        } finally {
            fonte.close()
        }
    }

    @Test fun aberturaComumUsaParalelo() {
        // Abertura progressiva comum (length UNSET, arquivo de 24 GB): tem que
        // criar o pool. A janela e o resto do arquivo, nao o pedaco de sonda.
        val fonte = ParaleloDataSource(null, emptyMap(), novaConexao = { url ->
            ConexaoFaixa(url, 24891962527L)
        }, dormir = { throw AssertionError("conexao viva nao deve esperar retry") })
        val exec = ParaleloDataSource::class.java.getDeclaredField("exec")
        exec.isAccessible = true
        var pool: java.util.concurrent.ExecutorService? = null
        try {
            val len = fonte.open(DataSpec.Builder()
                .setUri(android.net.Uri.parse("https://example.invalid/video.mkv"))
                .setPosition(0L)
                .setLength(C.LENGTH_UNSET.toLong())
                .build())
            assertEquals(24891962527L, len)
            pool = exec.get(fonte) as java.util.concurrent.ExecutorService
            assertTrue("abertura comum deve criar o pool", pool != null)
            val buf = ByteArray(16)
            assertEquals(16, fonte.read(buf, 0, 16))
        } finally {
            fonte.close()
            // Os fios do pool contam +1/-1 em Estat.conexoes: sem espera-los,
            // o saldo vaza para o assert do teste seguinte.
            pool?.let { assertTrue(it.awaitTermination(10, TimeUnit.SECONDS)) }
            assertEquals(0, fonte.stats.conexoes.get())
        }
    }

    @Test fun tvProbeStartsNoSpeculativeTransfersUntilConsumed() {
        val source = ParaleloDataSource(null, emptyMap(), conexoes = 2, pedaco = 1 shl 20,
            novaConexao = { url -> ConexaoFaixa(url, 12L * 1024 * 1024) }, extraPrefetch = true)
        val pending = ParaleloDataSource::class.java.getDeclaredField("pedidos").apply { isAccessible = true }
        try {
            source.open(DataSpec.Builder().setUri(android.net.Uri.parse("https://example.invalid/file.mkv")).build())
            val probe = ByteArray(1 shl 20)
            assertEquals(0, (pending.get(source) as Map<*, *>).size)
            assertEquals(probe.size, source.read(probe, 0, probe.size))
            assertEquals(1L, source.stats.requests.get())
            assertEquals(1, source.read(probe, 0, 1))
            assertEquals(3, (pending.get(source) as Map<*, *>).size)
        } finally { source.close() }
    }

    @Test fun exactRangesWithoutETagStillUseParallel() {
        val source = ParaleloDataSource(null, emptyMap(), novaConexao = { url ->
            object : ConexaoFaixa(url, 24L * 1024 * 1024) {
                override fun getHeaderField(name: String?): String? =
                    if (name == "ETag") null else super.getHeaderField(name)
            }
        })
        val executor = ParaleloDataSource::class.java.getDeclaredField("exec").apply { isAccessible = true }
        try {
            assertEquals(24L * 1024 * 1024, source.open(DataSpec.Builder()
                .setUri(android.net.Uri.parse("https://example.invalid/file.mkv")).build()))
            assertTrue(executor.get(source) != null)
            val buf = ByteArray(64 * 1024)
            var read = 0
            while (read < 2 * 1024 * 1024) {
                val n = source.read(buf, 0, buf.size)
                assertTrue(n > 0)
                read += n
            }
        } finally { source.close() }
    }

    @Test fun fimDoArquivoDivideOIndiceEntreAsConexoes() {
        // Ant-Man (Shield, 16/10/2026): o Media3 abriu os 4 002 478 bytes finais
        // de um arquivo de 50 881 735 023 para ler o indice (Cues). Pela conexao
        // unica, 24 s. Agora: sonda de 1 MB + o resto em pedacos pelo pool, ao
        // mesmo tempo, e os bytes chegam inteiros e em ordem.
        val total = 50881735023L
        val pos = 50877732545L
        val conexoes = java.util.Collections.synchronizedList(ArrayList<ConexaoFaixa>())
        val fonte = ParaleloDataSource(null, emptyMap(), novaConexao = { url ->
            object : ConexaoFaixa(url, total) {
                // Cada byte carrega o proprio offset: a ordem e conferivel.
                override fun getInputStream(): InputStream {
                    val r = getRequestProperty("Range")!!.removePrefix("bytes=")
                    val ini = r.substringBefore('-').toLong()
                    val fim = r.substringAfter('-').let { if (it.isEmpty()) total - 1 else it.toLong() }
                    return ByteArrayInputStream(ByteArray((fim - ini + 1).toInt()) { ((ini + it) % 251).toByte() })
                }
            }.also { conexoes += it }
        }, dormir = { throw AssertionError("conexao viva nao deve esperar retry") })
        val exec = ParaleloDataSource::class.java.getDeclaredField("exec")
        exec.isAccessible = true
        var pool: java.util.concurrent.ExecutorService? = null
        try {
            val len = fonte.open(DataSpec.Builder()
                .setUri(android.net.Uri.parse("https://example.invalid/video.mkv"))
                .setPosition(pos)
                .setLength(C.LENGTH_UNSET.toLong())
                .build())
            assertEquals(total - pos, len)
            pool = exec.get(fonte) as java.util.concurrent.ExecutorService?
            assertTrue("o fim do arquivo deve usar o pool", pool != null)
            val buf = ByteArray(1 shl 16)
            var lidos = 0L
            while (true) {
                val n = fonte.read(buf, 0, buf.size)
                if (n == C.RESULT_END_OF_INPUT) break
                for (i in 0 until n) assertEquals(((pos + lidos + i) % 251).toByte(), buf[i])
                lidos += n
            }
            assertEquals(total - pos, lidos)
            val faixas = conexoes.map { it.getRequestProperty("Range") }
            assertEquals("bytes=$pos-${pos + (1 shl 20) - 1}", faixas[0])
            // A sonda fica com 1/4 da janela; o resto vai em 3 pedacos contiguos
            // ate o ultimo byte (a ordem de criacao depende dos fios).
            assertEquals(4, faixas.size)
            val pedacos = faixas.drop(1).map { f ->
                val r = f!!.removePrefix("bytes=")
                r.substringBefore('-').toLong() to r.substringAfter('-').toLong()
            }.sortedBy { it.first }
            assertEquals(pos + (total - pos + 3) / 4, pedacos.first().first)
            assertEquals(total - 1, pedacos.last().second)
            for (i in 1 until pedacos.size) assertEquals(pedacos[i - 1].second + 1, pedacos[i].first)
        } finally {
            fonte.close()
            pool?.let { assertTrue(it.awaitTermination(10, TimeUnit.SECONDS)) }
            assertEquals(0, fonte.stats.conexoes.get())
        }
    }

    // Le a janela inteira e devolve os Ranges pedidos.
    private fun lerFim(total: Long, janela: Long): Pair<List<String>, Boolean> {
        val conexoes = java.util.Collections.synchronizedList(ArrayList<ConexaoFaixa>())
        val fonte = ParaleloDataSource(null, emptyMap(), novaConexao = { url ->
            ConexaoFaixa(url, total).also { conexoes += it }
        }, dormir = { throw AssertionError("conexao viva nao deve esperar retry") })
        val exec = ParaleloDataSource::class.java.getDeclaredField("exec")
        exec.isAccessible = true
        var pool: java.util.concurrent.ExecutorService? = null
        try {
            val len = fonte.open(DataSpec.Builder()
                .setUri(android.net.Uri.parse("https://example.invalid/video.mkv"))
                .setPosition(total - janela)
                .setLength(C.LENGTH_UNSET.toLong())
                .build())
            assertEquals(janela, len)
            pool = exec.get(fonte) as java.util.concurrent.ExecutorService?
            val buf = ByteArray(1 shl 16)
            var lidos = 0L
            while (true) {
                val n = fonte.read(buf, 0, buf.size)
                if (n == C.RESULT_END_OF_INPUT) break
                lidos += n
            }
            assertEquals(janela, lidos)
        } finally {
            fonte.close()
            pool?.let { assertTrue(it.awaitTermination(10, TimeUnit.SECONDS)) }
        }
        return conexoes.map { it.getRequestProperty("Range")!! } to (pool != null)
    }

    @Test fun indiceMenorQueASondaTambemSeDivide() {
        // Outro remux (Shield, 17/10/2026): 612 132 bytes finais, 5,3 s pela
        // conexao unica. A sonda ja cobria a janela; agora fica com 1/4 dela.
        val (faixas, pool) = lerFim(54212259960L, 612132L)
        assertTrue(pool)
        assertEquals(4, faixas.size)
    }

    @Test fun fimDoArquivoMinusculoSegueNaConexaoUnica() {
        // 200 KB finais: menos de dois pedacos minimos, nada de pool.
        val (faixas, pool) = lerFim(24891962527L, 200L shl 10)
        assertFalse(pool)
        assertEquals(1, faixas.size)   // The probe already covers the requested tail.
    }

    // Link do addon que redireciona (307) para o CDN do debrid; o host em
    // `vencido` responde 403 (link vencido).
    private class Rede(val total: Long) {
        val noAddon = AtomicInteger()
        val noCdn = AtomicInteger()
        @Volatile var cdn = "https://cdn1.invalid/f?token=a"
        @Volatile var vencido = ""
        // Host que responde 200 com um "clipe de erro" de 5000 bytes.
        @Volatile var clipe = ""
        fun conexao(url: URL): HttpURLConnection =
            if (url.host == "addon.invalid") {
                noAddon.incrementAndGet()
                val destino = cdn
                object : ConexaoFalsa(url) {
                    override fun getResponseCode(): Int = 307
                    override fun getHeaderField(name: String?): String? =
                        if (name == "Location") destino else null
                }
            } else {
                noCdn.incrementAndGet()
                val recusa = url.host == vencido
                if (url.host == clipe) object : ConexaoFalsa(url) {
                    override fun getResponseCode(): Int = HTTP_OK
                    override fun getContentLengthLong(): Long = 5000
                    override fun getInputStream(): InputStream = ByteArrayInputStream(ByteArray(5000))
                    override fun getHeaderField(name: String?): String? = null
                } else object : ConexaoFaixa(url, total) {
                    override fun getResponseCode(): Int = if (recusa) HTTP_FORBIDDEN else super.getResponseCode()
                }
            }
    }

    private fun abrirDois(fonte: ParaleloDataSource, pos: Long) {
        try {
            fonte.open(DataSpec.Builder()
                .setUri(android.net.Uri.parse("https://addon.invalid/play/abc"))
                .setPosition(pos).setLength(2L).build())
        } finally { fonte.close() }
    }

    @Test fun aberturaSeguinteVaiDiretoAoDestinoDoAddon() {
        val rede = Rede(24891962527L)
        val destinos = DestinosAddon(agora = { 1000L })
        val nova = { ParaleloDataSource(null, emptyMap(), destinos = destinos, novaConexao = rede::conexao,
            dormir = { throw AssertionError("nao deve esperar retry") }) }
        abrirDois(nova(), 0L)
        assertEquals(1, rede.noAddon.get())
        // Indice no fim, volta ao inicio, seek: nenhuma passa de novo pelo addon.
        abrirDois(nova(), 24891962000L)
        abrirDois(nova(), 5000L)
        assertEquals(1, rede.noAddon.get())
        assertEquals(3, rede.noCdn.get())
    }

    @Test fun destinoRecusadoVoltaAoAddonEGuardaONovo() {
        val rede = Rede(24891962527L)
        val destinos = DestinosAddon(agora = { 1000L })
        val nova = { ParaleloDataSource(null, emptyMap(), destinos = destinos, novaConexao = rede::conexao,
            dormir = { throw AssertionError("nao deve esperar retry") }) }
        abrirDois(nova(), 0L)
        // O link do CDN venceu: 403 no destino guardado, o addon da um novo.
        rede.vencido = "cdn1.invalid"
        rede.cdn = "https://cdn2.invalid/f?token=b"
        val cdnAntes = rede.noCdn.get()
        abrirDois(nova(), 7000L)
        assertEquals(2, rede.noAddon.get())
        assertEquals(cdnAntes + 2, rede.noCdn.get())   // cdn1 recusou, cdn2 serviu
        assertEquals("cdn2.invalid", destinos.buscar("https://addon.invalid/play/abc")?.host)
        // E a abertura seguinte ja vai direto ao cdn2.
        abrirDois(nova(), 9000L)
        assertEquals(2, rede.noAddon.get())
    }

    @Test fun destinoQueServeOutroArquivoVoltaAoAddon() {
        // O CDN vencido responde 200 com um clipe de erro de 5000 bytes em vez
        // de 403: o tamanho nao bate com o do arquivo, entao nao e ele.
        val rede = Rede(24891962527L)
        val destinos = DestinosAddon(agora = { 1000L })
        val nova = { ParaleloDataSource(null, emptyMap(), destinos = destinos, novaConexao = rede::conexao,
            dormir = { throw AssertionError("nao deve esperar retry") }) }
        abrirDois(nova(), 0L)
        assertEquals(24891962527L, destinos.tamanhoDe("https://addon.invalid/play/abc"))
        rede.clipe = "cdn1.invalid"
        rede.cdn = "https://cdn2.invalid/f?token=b"
        val fonte = nova()
        val len = try {
            fonte.open(DataSpec.Builder()
                .setUri(android.net.Uri.parse("https://addon.invalid/play/abc"))
                .setPosition(7000L).setLength(2L).build())
        } finally { fonte.close() }
        assertEquals(2L, len)
        assertEquals(2, rede.noAddon.get())
        assertEquals("cdn2.invalid", destinos.buscar("https://addon.invalid/play/abc")?.host)
    }

    @Test fun destinoVencidoNaoEReusado() {
        val rede = Rede(24891962527L)
        var agora = 0L
        val destinos = DestinosAddon(agora = { agora })
        val nova = { ParaleloDataSource(null, emptyMap(), destinos = destinos, novaConexao = rede::conexao,
            dormir = { throw AssertionError("nao deve esperar retry") }) }
        abrirDois(nova(), 0L)
        agora = DestinosAddon.VALIDADE_MS
        abrirDois(nova(), 0L)
        assertEquals(2, rede.noAddon.get())
    }

    @Test fun semRedirecionamentoNadaEGuardado() {
        val destinos = DestinosAddon(agora = { 0L })
        destinos.lembrar("https://cdn.invalid/f", URL("https://cdn.invalid/f"))
        assertEquals(null, destinos.buscar("https://cdn.invalid/f"))
    }

    @Test fun janelaVaziaAbreSemConectar() {
        // DataSpec de 0 byte: abre vazio, sem Range invalido (pos-1) nem 416.
        val aberturas = AtomicInteger()
        val fonte = ParaleloDataSource(null, emptyMap(), novaConexao = { url ->
            aberturas.incrementAndGet()
            ConexaoFaixa(url, 24891962527L)
        }, dormir = { throw AssertionError("janela vazia nao deve esperar retry") })
        val len = fonte.open(DataSpec.Builder()
            .setUri(android.net.Uri.parse("https://example.invalid/video.mkv"))
            .setPosition(613230448L)
            .setLength(1L)
            .build().also { d ->
                // O Builder do media3 recusa length=0, mas o campo e public: abrir()
                // tem que abrir vazio em vez de pedir o Range invalido (pos-1).
                val campo = DataSpec::class.java.getDeclaredField("length")
                campo.isAccessible = true
                campo.set(d, 0L)
            })
        assertEquals(0L, len)
        assertEquals(0, aberturas.get())
        assertEquals(C.RESULT_END_OF_INPUT.toLong(), fonte.read(ByteArray(2), 0, 2).toLong())
        fonte.close()
    }

    @Test fun aberturaInicialRepeteSemEsperarNaPrimeiraFalha() {
        val aberturas = AtomicInteger()
        val esperas = ArrayList<Long>()
        val fonte = ParaleloDataSource(null, emptyMap(),
            novaConexao = { url ->
                val tentativa = aberturas.incrementAndGet()
                if (tentativa == 1) object : ConexaoFalsa(url) {
                    override fun getResponseCode(): Int = throw IOException("sem rota")
                } else ConexaoFalsa(url)
            },
            dormir = { esperas += it })
        fonte.conectarComRetry(URL("https://example.invalid/video.mkv"), 0, 1023, 0L)
        fonte.close()
        assertEquals(2, aberturas.get())
        assertEquals(emptyList<Long>(), esperas)
    }

    @Test fun closeDesconectaAberturaEmVoo() {
        val entrou = CountDownLatch(1)
        val saiu = CountDownLatch(1)
        val conexao = object : ConexaoFalsa(URL("https://example.invalid/video.mkv")) {
            override fun getResponseCode(): Int {
                entrou.countDown()
                while (!desconectou.get()) Thread.sleep(5)
                throw IOException("desconectada")
            }
        }
        val aberturas = AtomicInteger()
        val fonte = ParaleloDataSource(null, emptyMap(),
            novaConexao = { aberturas.incrementAndGet(); conexao },
            dormir = { throw AssertionError("cancelamento nao deve repetir") })
        val erro = AtomicReference<IOException?>()
        val t = Thread {
            try { fonte.conectarComRetry(conexao.url, 0, 1023) }
            catch (e: IOException) { erro.set(e) }
            finally { saiu.countDown() }
        }
        t.start()
        assertTrue(entrou.await(2, TimeUnit.SECONDS))

        fonte.close()

        assertTrue(saiu.await(2, TimeUnit.SECONDS))
        assertTrue(conexao.desconectou.get())
        assertEquals(1, aberturas.get())
        assertTrue("close deve sair como InterruptedIOException, recebeu ${erro.get()}", erro.get() is InterruptedIOException)
        // O finally libera `saiu` imediatamente antes de Thread.run retornar.
        t.join(200)
        assertFalse(t.isAlive)
    }
}
