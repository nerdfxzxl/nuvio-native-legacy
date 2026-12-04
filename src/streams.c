#include "stream_id_p6.h"
#include "streams.h"
#include "fonteid_p1.h"
#include "stream_reload_p3.h"
#include "episodeicon.h"
#include "mediaurl.h"
#include "plrui.h"
#include "ondever.h"
#include "naovideo.h"
#include "fonteantecipa.h"
#include "xtream.h"
#include "fonteparalela.h"
#include "tex_cache.h"
#include "livetv_regras.h"
#include "idioma.h"
#include "linguas.h"
#include "badges.h"
#include "selospacote.h"
#include "logotitulo.h"
#include "tex_cache.h"
#include "catalogo.h"
#include "limpa.h"
#include "vazao.h"
#include <ctype.h>
#include <arpa/inet.h>
#include <strings.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include "rede.h"
#include "gfx.h"
#include "text.h"
#include "anim.h"
#include "layout.h"
#include "ilha.h"
#include "ajustes.h"
#ifdef NV_ANDROID
#include "android.h"
#endif   /* ajustes_qualidade: o teto de "Qualidade maxima" */
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>
#include <math.h>
#include <stdarg.h>
#include "addons.h"
#include "marco.h"
#include "debrid.h"
#include "perfisessao.h"
#include "fonteregra.h"
#include "fontepref.h"
#include "p2p.h"
#include "p2pmotor.h"
#include "fonteauto.h"
#include "fontenota.h"
#include "linguas.h"
#include "fontesmortas.h"
#include "video.h"
#include "botoes.h"
#include "ponteiro.h"
#include "rolagemtoque.h"
#include "player.h"
#include "plrilha.h"
#include "partes.h"
#include "ctxlista.h"
#include "teclado.h"  // TECLADO_MAX buffer sizing; stream search itself uses sistexto
#include "sistexto.h"
#define NV_ESCALA_TELA   // o arquivo inteiro mede pela tela virtual (escala.h)
#include "escala.h"

// A FOLHA DE FONTES (dono, 02/10: "muito infantil, nao ta polida como o
// resto"; aprovou o mockup "E" num canvas de tres rodadas). A folha encosta na
// borda direita e se funde com a arte por um degrade; a lista e AGRUPADA POR
// RESOLUCAO, e cada linha diz primeiro a QUALIDADE ("Dolby Vision", "BluRay
// Remux") — o nome do addon ("[AD] Debridio 4K") nao diz nada sobre a fonte
// e era a primeira coisa que a linha mostrava. O resto da linha de antes
// (provedor, descricao, meta, seis selos) lia como planilha.
// A ILHA DO MOCKUP APROVADO (Glass UI, design/glass-ilha "Fontes", e o
// player-mockup de 03/10): 820 de largura, a 40 das bordas, raio 36 — a
// mesma folha dos Episodios no player.
#include "telefoneui.h"
#define FOLHA_W        telefoneui_largura(850.0f, NV_TELA_W, FOLHA_MARGEM)
#define FOLHA_MARGEM    40.0f
#define FOLHA_RAIO_IL   36.0f
#define FOLHA_PAD_E     42.0f  // larger cards with a comfortable inset
#define FOLHA_PAD_D     44.0f
#define FOLHA_TXT       26.0f  // do cartao ao texto
// Sources grows from the clock island: plrilha in the player, ilha_corpo on
// browsing pages. Without a visible clock, keep the right-edge sheet.
// folhaOY places content below the clock header; folhaBase ends the list.
static float folhaOY, folhaBase, folhaDica;
// Tab change (add-on / filter tabs): the focus pill slides to the new tab and
// the list slides in with a fade, 200 ms ease-out. Time based, no extra pass.
#define FOLHA_TROCA_MS 200.0f
static int filtroVisto = -2, trocaDir;
static Uint32 trocaDesde;
static float pillX, pillW = -1.0f, pillDeX, pillDeW;   // x relative to the list column
static int folhaRelogio; // Latched at opening, retained through closing.
static int folhaIlha(void); // Player uses same official selector layout within plrilha.
static int folhaOpcoesEp, folhaOpcoesFoco, folhaOpcoesEscolha = -1;
static int folhaOpcoesVisto;
#define FOLHA_ILHA_Y     48.0f   // plrilha.c: Y_TOPO
#define FOLHA_ILHA_CAB   64.0f   // plrilha.c: CAB_H (a linha da hora)
#define FOLHA_ILHA_BASE  48.0f   // margem de baixo = a de cima
#define FOLHA_ILHA_PAD   22.0f   // do cabecalho ao kicker, como os Episodios
// OFFICIAL NUVIO TV SELECTOR: the addon chips are the first row, followed
// directly by provider headings and individual stream cards. Search sits just
// outside the panel, aligned with the chip row and expanding to the left.
#define FOLHA_ABAS_Y    24.0f  // top inset of the official addon-chip row
#define FOLHA_ABAS_H    56.0f
#define FOLHA_ABA_H     48.0f  // roomier focus target, closer to official TV chips
#define FOLHA_TOPO     (FOLHA_ABAS_Y + FOLHA_ABAS_H + 24.0f + folhaOY + folhaDica)
static void medirCabecalho(void);
#define FOLHA_LINHA_H  112.0f  // card sem marca e sem arquivo
#define FOLHA_PROV_H    24.0f  // provider heading above each new addon group
#define FOLHA_MARCA_H   30.0f  // "SUA ESCOLHA ANTERIOR" / "REPRODUZINDO AGORA"
#define FOLHA_ARQ_H     34.0f  // nome do arquivo, so na linha em foco
#define FOLHA_FIT_H     32.0f  // StreamFit: evidencia da conexao, so na linha em foco
#define FOLHA_FAIXA_H   28.0f  // idiomas declarados pelo addon, antes de reproduzir
#define FOLHA_LINHA_GAP  8.0f
#define FOLHA_SEC_H     64.0f  // cabecalho "4K  ULTRA HD ... 3 fontes"
#define FOLHA_SEC_GAP   26.0f
#define FOLHA_RAIO      22.0f
#define FOLHA_SELO_H    24.0f
#define FOLHA_SELO_NUVIO_H  32.0f  // logos menores (dono, 02/10: "ficaram muito grande")
#define FOLHA_AUDIO_W  60.0f
#define FOLHA_AUDIO_N   8
#define FOLHA_AUDIO_BAR 4.0f
#define FOLHA_AUDIO_GAP 4.0f
// Canal 0..255 saturado: as tintas secundarias somam um degrau ao canal, e
// sobre realce escuro a principal ja e 255.
#define C8(v) ((v)>255?255:(v))

static Stream *lista;
static NvP3Reload p3Reload;
static int p3Replacing;
static void p3ReloadAbort(void);
static void p3CapturarFocoAtual(void);
static int n = 0;
// Workers publish source mutations; UI caches consume this revision.
static _Atomic unsigned folhaRevisao;
static void folhaDados(void);
static float linhaTopo(int row);
static int cacheConfirmado(const Stream *s) {
  return s->emCache && !s->cacheNegado && (!s->foraCache || s->cacheNativo) && !s->urlP2P && !s->naoVideo;
}
static void cacheConfirmar(Stream *s) {
  s->emCache = 1;
  s->cacheNegado = 0;
  s->cacheNativo = 1;
  atomic_fetch_add(&folhaRevisao, 1);
}
// ORDEM DE EXIBICAO (#221). `lista` so cresce no fim (stream_lista_acrescentar)
// e e por isso que os indices dela nao mudam com a busca em andamento: a
// verificacao, a fonte tocando, a preferida e as excluidas sao todas indices.
// O que a pessoa ve, e a ordem que o automatico usa para desempatar, e por
// `chave` = (addon << 16) | posicao dentro da resposta dele: a mesma ordem da
// lista inteira de antes, montada na ordem dos addons. `exib[k]` e o indice
// da k-esima na tela. Lista inteira (stream_definir_lista): chave = indice.
static unsigned *chave;
static int *exib;
#define ORD(k) (exib ? exib[k] : (k))
#define AUTO_EXCL_MAX 32
static int automaticasExcluidas[AUTO_EXCL_MAX];
static int nAutomaticasExcluidas;
// #409: so Android publica estas capacidades. -1 preserva LG/Tizen/host.
static int decoder4k[4] = { -1, -1, -1, -1 }; // HEVC, AVC, VP9, AV1
static int decoderFalhaAltura[4];             // apenas a lista atual
static int excedeDecoder(const Stream *s);
static pthread_mutex_t autoExclTrava = PTHREAD_MUTEX_INITIALIZER;
// Trava entre a lista e os fios de verificacao (ver Lote, abaixo): a troca de
// lista e as leituras/escritas dos fios em `lista[]` passam por ela.
static pthread_mutex_t verTrava = PTHREAD_MUTEX_INITIALIZER;
// Sobe a cada lista nova, sob verTrava. A verificacao compara antes de gravar a
// url resolvida: indice de uma lista nao vale na seguinte (ver verificarUma).
static unsigned listaGeracao;
static void cancelarConferenciasSemTrava(void);
static int atual = -1, recarregar;
static _Atomic int canalFolha;
static _Atomic int pedidoVod = 1;
static int filtrosVod(void) { return pedidoVod && !canalFolha; }
void stream_filtro_tipo(const char *tipo) {
  pedidoVod = nv_tipo_vod(tipo && tipo[0] ? tipo : "movie");
}
static unsigned recarregarFonteContexto;
static NvPerfilSessao recarregarFontePerfil;
static SDL_Keycode recarregarFonteConfirmacao;
static int recarregarFontePode(void) {
  return !canalFolha && recarregarFonteContexto &&
      nv_perfil_sessao_atual(recarregarFontePerfil) &&
      recarregarFonteContexto == player_recarregar_contexto();
}
static char contexto[320];
// O ALVO DA LISTA — issue #101. Ver a nota longa em streams.h: `alvoPedido` e
// o carimbo do proximo pedido e `alvoLista` o da lista que esta em memoria.
// 64 e o mesmo tamanho que app.c usa para montar "tt1234567:99:99" e para os
// ids de canal do stalker/xtream, que sao os maiores que passam por aqui.
static char alvoPedido[NV_STREAM_ID_CAP], alvoLista[NV_STREAM_ID_CAP];
static int streamAlvoRecusado;
static pthread_mutex_t fitMetaTrava = PTHREAD_MUTEX_INITIALIZER;
// RUNTIME PER EXACT TARGET (F03). A few recent targets, each with its two
// provenances kept apart: metadata (TMDB/Cinemeta/addon runtime) and the
// player's real media duration. Media beats metadata of the same target; a
// target never inherits another's runtime. Different producers (the detail's
// TMDB sheet, the player) may report for different targets at once, which is
// why a single slot would lose data.
#define FIT_DUR_SLOTS 8
typedef struct { char alvo[NV_STREAM_ID_CAP]; double metaSeg, midiaSeg; unsigned uso; } FitDur;
static FitDur fitDur[FIT_DUR_SLOTS];
static unsigned fitDurUso;
static double (*fitMetaFonte)(const char *alvo);
static char fitFotoAlvo[NV_STREAM_ID_CAP];
static double fitFotoSeg;
static StreamfitDuracao fitFotoOrigem;
static StreamfitFoto fitFoto;
static StreamfitResultado *fitResultados;
static unsigned char *fitClasses;
static int fitCap, fitN;
static int aberta;

void stream_fit_duracao(const char *alvo, double seg, StreamfitDuracao origem) {
  FitDur *d = NULL, *velho = &fitDur[0];
  if (!alvo || !*alvo || strlen(alvo) >= sizeof fitDur[0].alvo) return;
  if (!isfinite(seg) || seg < 1 || seg > 86400) seg = 0;
  pthread_mutex_lock(&fitMetaTrava);
  for (int i = 0; i < FIT_DUR_SLOTS; i++) {
    if (!strcmp(fitDur[i].alvo, alvo)) { d = &fitDur[i]; break; }
    if (!fitDur[i].alvo[0]) { if (velho->alvo[0]) velho = &fitDur[i]; }
    else if (velho->alvo[0] && fitDur[i].uso < velho->uso) velho = &fitDur[i];
  }
  if (!d && seg > 0 && origem != SF_DUR_DESCONHECIDA) {
    d = velho; memset(d, 0, sizeof *d);
    snprintf(d->alvo, sizeof d->alvo, "%s", alvo);
  }
  if (d) {
    // Zero clears only the provenance it names; unknown clears both.
    if (origem == SF_DUR_MEDIA) d->midiaSeg = seg;
    else if (origem == SF_DUR_METADATA) d->metaSeg = seg;
    else d->midiaSeg = d->metaSeg = 0;
    d->uso = ++fitDurUso;
    if (!d->midiaSeg && !d->metaSeg) d->alvo[0] = 0;
  }
  pthread_mutex_unlock(&fitMetaTrava);
}
void stream_fit_fonte_metadados(double (*fonte)(const char *alvo)) { fitMetaFonte = fonte; }

static void fitAbrir(void) {
  double meta = 0, midia = 0;
  streamfit_foto(&fitFoto, streamfit_agora_ms());
  snprintf(fitFotoAlvo, sizeof fitFotoAlvo, "%s", alvoPedido);
  pthread_mutex_lock(&fitMetaTrava);
  if (fitFotoAlvo[0])
    for (int i = 0; i < FIT_DUR_SLOTS; i++)
      if (!strcmp(fitDur[i].alvo, fitFotoAlvo)) { meta = fitDur[i].metaSeg; midia = fitDur[i].midiaSeg; break; }
  pthread_mutex_unlock(&fitMetaTrava);
  // The catalog lookup runs on the UI thread (the sheet opens there) and only
  // answers for this exact target; a mismatch answers 0.
  if (!midia && !meta && fitFotoAlvo[0] && fitMetaFonte) {
    double v = fitMetaFonte(fitFotoAlvo);
    meta = isfinite(v) && v >= 1 && v <= 86400 ? v : 0;
  }
  fitFotoSeg = midia ? midia : meta;
  fitFotoOrigem = midia ? SF_DUR_MEDIA : meta ? SF_DUR_METADATA : SF_DUR_DESCONHECIDA;
  fitN = 0;
  atomic_fetch_add(&folhaRevisao, 1);
}

// Cache by stable raw index, not display position. URL resolution and new
// measurements while open do not reclassify an existing card. New arrivals
// use the same frozen host/network/runtime evidence as the initial cards.
static void fitAtualizar(void) {
  if (n > fitCap) {
    int cap = n + 32;
    StreamfitResultado *r = realloc(fitResultados, (size_t)cap * sizeof *r);
    unsigned char *c = realloc(fitClasses, (size_t)cap);
    if (r) fitResultados = r;
    if (c) fitClasses = c;
    if (!r || !c) return;
    fitCap = cap;
  }
  while (fitN < n && fitN < fitCap) {
    Stream *s = &lista[fitN];
    // A new title must never inherit the previous title's frozen runtime.
    double seg = !strcmp(alvoLista, fitFotoAlvo) ? fitFotoSeg : 0;
    fitClasses[fitN] = (unsigned char)streamfit_classificar(&fitFoto, s->url,
                                      s->tamanhoBytes, seg, &fitResultados[fitN]);
    fitN++;
  }
}

StreamfitClasse stream_fit_folha_estado(int indice, StreamfitResultado *saida) {
  StreamfitResultado r = {0};
  if (aberta && indice >= 0 && indice < fitN && indice < n) r = fitResultados[indice];
  if (saida) *saida = r;
  return r.classe;
}
// Platforms whose network epoch can become known (redemarca fed by the
// Android ConnectivityManager monitor). Tests may force it.
#ifndef STREAMFIT_REDE_EXISTE
#ifdef NV_ANDROID
#define STREAMFIT_REDE_EXISTE 1
#else
#define STREAMFIT_REDE_EXISTE 0
#endif
#endif
static int fitPesada(int i) { return i >= 0 && i < fitN && fitClasses && fitClasses[i] == SF_PESADA; }
static void fitMbps(char *dst, size_t n, double kbps) {
  vazao_fmt_mbps(dst, n, kbps > 2e9 ? 2000000000 : (int)(kbps + .5), '.');
  plrui_decimal(dst);
}
// As duas linhas de uma medida REAL (razao SF_BITRATE_ESTIMADO): de onde veio o
// numero, a idade, a velocidade sustentada do host e a demanda estimada.
static void fitLinhasDe(const StreamfitResultado *rp, char *l1, size_t n1, char *l2, size_t n2) {
  const StreamfitResultado r = *rp;
  char idade[48], sust[64], nec[24], orc[24], mb[24];
  unsigned long min = (unsigned long)(r.idadeMs / 60000u);
  if (min < 1) snprintf(idade, sizeof idade, "%s", i18n("agora"));
  else if (min < 60) snprintf(idade, sizeof idade, i18n("há %d min"), (int)min);
  else snprintf(idade, sizeof idade, i18n("há %d h"), (int)(min / 60));
  fitMbps(mb, sizeof mb, r.sustentadoKbps);
  snprintf(sust, sizeof sust, i18n("%s Mbps sustentados"), mb);
  snprintf(l1, n1, "%s · %s · %s",
           i18n(r.origem == SF_ORIGEM_PASSIVA ? "Reprodução recente" : "Diagnóstico"), idade, sust);
  fitMbps(nec, sizeof nec, r.necessarioKbps);
  fitMbps(orc, sizeof orc, r.otimoKbps);
  if (l2 && n2) snprintf(l2, n2, i18n("precisa ~%s de %s Mbps disponíveis"), nec, orc);
}
// THE FOCUSED ROW'S CONNECTION LINES (F03). Only real evidence is spelled
// out: where the number came from and how old it is, the sustained speed of
// THIS source's host, then the estimated average demand against the budget.
// Every unknown case says so on one line, with the reason. `l2` may be NULL.
// Returns the frozen class of raw index `i`.
static StreamfitClasse fitTexto2(int i, char *l1, size_t n1, char *l2, size_t n2) {
  StreamfitResultado r;
  StreamfitClasse c = stream_fit_folha_estado(i, &r);
  if (l2 && n2) l2[0] = 0;
  if (r.razao == SF_BITRATE_ESTIMADO) {
    fitLinhasDe(&r, l1, n1, l2, n2);
    return c;
  }
  switch (r.razao) {
    case SF_SEM_REDE:
      // Only a platform with a network epoch source (Android) can ever have
      // data here. LG, Samsung TPK/WGT and desktop never do: no line at all,
      // instead of a permanent "no data" on every focused row.
      if (STREAMFIT_REDE_EXISTE) snprintf(l1, n1, "%s", i18n("Conexão: sem dados desta rede"));
      else if (n1) l1[0] = 0;
      break;
    case SF_SEM_TAMANHO: snprintf(l1, n1, "%s", i18n("Conexão: tamanho do arquivo não informado")); break;
    case SF_SEM_DURACAO: snprintf(l1, n1, "%s", i18n("Conexão: duração do título desconhecida")); break;
    case SF_SEM_HOST:    snprintf(l1, n1, "%s", i18n("Conexão: servidor só conhecido ao tocar")); break;
    default:             snprintf(l1, n1, "%s", i18n("Conexão: servidor ainda não medido")); break;
  }
  return c;
}
// One-line form (tests and logs); the sheet draws the two lines itself.
__attribute__((unused)) static StreamfitClasse fitTexto(int i, char *dst, size_t n) {
  char l2[128];
  StreamfitClasse c = fitTexto2(i, dst, n, l2, sizeof l2);
  if (l2[0]) { size_t k = strlen(dst); snprintf(dst + k, n - k, " · %s", l2); }
  return c;
}
// Lines the focused row opens for it: two with evidence, one when unknown.
// Frozen with the snapshot, so a row never changes height while open.
static int fitLinhas(int i) {
  StreamfitResultado r;
  stream_fit_folha_estado(i, &r);
  if (r.razao == SF_SEM_REDE && !STREAMFIT_REDE_EXISTE) return 0;
  return r.razao == SF_BITRATE_ESTIMADO ? 2 : 1;
}
void stream_definir_alvo(const char *id) {
  if (!nv_stream_id_valid(id)) {
    streamAlvoRecusado=1; alvoPedido[0]=0;
    stream_invalidar("invalid stream target"); return;
  }
  streamAlvoRecusado=0;
  if (strcmp(alvoPedido,id)) {
    p3ReloadAbort();
    // A new request must never expose a previous title's rows while its
    // own addons are still pending. This also revokes old row ordinals.
    if (alvoLista[0] && strcmp(alvoLista,id)) stream_invalidar("new source target");
  }
  nv_stream_id_copy(alvoPedido,sizeof alvoPedido,id);
}
int stream_pedido_do_alvo(const char *id) {
  return !streamAlvoRecusado && nv_stream_id_valid(id) && !strcmp(alvoPedido,id);
}
int stream_lista_do_alvo(const char *id) {
  if (!id || !*id || !alvoLista[0] || n < 1) return 0;
  return !strcmp(alvoLista, id);
}
void stream_definir_atual(int i) { atual = i >= 0 && i < n ? i : -1; }
int stream_atual(void) { return atual; }

// A FONTE QUE A PESSOA JA TINHA ESCOLHIDO neste titulo, quando ela existe
// nesta lista. Quem a encontra e fontepref.c (a regra de igualdade mora la);
// aqui ela e so um indice que entra NA FRENTE da fila de verificacao.
//
// Por que um indice guardado e nao um parametro de stream_primeira_boa: a
// verificacao roda em fio proprio, disparada por app.c com a lista ja pronta,
// e acrescentar parametro obrigaria o fio a carregar o id do titulo — que ele
// nao tem e nao deveria precisar ter.
static int preferida = -1;
void stream_preferir(int i) { preferida = (i >= 0 && i < n) ? i : -1; }
int stream_preferida(void) { return preferida; }
static int automaticaExcluidaSemTrava(int indice) {
  int i;
  for (i = 0; i < nAutomaticasExcluidas; i++)
    if (automaticasExcluidas[i] == indice) return 1;
  return 0;
}
static int automaticaExcluida(int indice) {
  int resultado;
  pthread_mutex_lock(&autoExclTrava);
  resultado = automaticaExcluidaSemTrava(indice);
  pthread_mutex_unlock(&autoExclTrava);
  return resultado;
}
static int ehInformativa(const Stream *s) {
  // `naoVideo`: a sonda ja viu a URL responder pagina; o nome (naovideo_nome)
  // pega a linha de aviso antes de qualquer pedido.
  return s->naoVideo || naovideo_nome(s->rotulo, s->descricao, s->altura, s->tamanhoMB);
}
void stream_filtro_dados(const Stream *s, FonteFiltroDados *dados) {
  if (!dados) return;
  if (!s) { memset(dados, 0, sizeof *dados); return; }
  if (s->filtroLido) { *dados = s->filtro; return; }
  char texto[sizeof s->rotulo + sizeof s->descricao + 2], resolucao[24] = "";
  snprintf(texto, sizeof texto, "%s\n%s", s->rotulo, s->descricao);
  if (s->altura > 0) snprintf(resolucao, sizeof resolucao, "%dp", s->altura);
  FonteFiltroEntrada entrada = {0};
  entrada.resolucao = resolucao; entrada.filename = s->arquivo; entrada.texto = texto;
  entrada.tamanhoBytes = s->tamanhoBytes;
  if (!entrada.tamanhoBytes && s->tamanhoMB > 0)
    entrada.tamanhoBytes = (uint64_t)s->tamanhoMB > UINT64_MAX / UINT64_C(1048576)
                        ? UINT64_MAX : (uint64_t)s->tamanhoMB * UINT64_C(1048576);
  int naoVod = s->filtro.naoVod;
  fontefiltro_classificar(&entrada, dados);
  dados->naoVod = naoVod;
}
static void filtroCompletar(Stream *s) {
  if (!s->filtroLido) { stream_filtro_dados(s, &s->filtro); s->filtroLido = 1; }
}
static void filtroEscopo(Stream *s) {
  s->filtro.naoVod = !filtrosVod() || fontefalha_addon_ao_vivo(s->addonChave);
}
void stream_filtro_atualizar(void) {
  pthread_mutex_lock(&verTrava);
  for (int i = 0; i < n; i++) filtroEscopo(&lista[i]);
  atomic_fetch_add(&folhaRevisao, 1);
  pthread_mutex_unlock(&verTrava);
}
int stream_filtro_permite(const Stream *s) {
  if (!s) return 0;
  if (!fontefalha_filtro_ativo()) return 1;
  FonteFiltroConfig cfg; FonteFiltroDados dados;
  fontefalha_filtro(&cfg); stream_filtro_dados(s, &dados);
  return fontefiltro_permite(&cfg, &dados);
}
int stream_filtro_bloqueou(void) {
  if (!fontefalha_filtro_ativo()) return 0;
  FonteFiltroConfig cfg; fontefalha_filtro(&cfg);
  pthread_mutex_lock(&verTrava);
  int bloqueou = n > 0;
  for (int i = 0; i < n && bloqueou; i++)
    if (fontefiltro_permite(&cfg, &lista[i].filtro)) bloqueou = 0;
  pthread_mutex_unlock(&verTrava);
  return bloqueou;
}
// Fora do automatico: ja descartada nesta sessao OU linha de aviso/placeholder do
// addon ("Meteor - Not configured", "Embed69 - {}", "... error"). Esses so ficam
// na folha manual (#284: 75% Android / 60% Samsung / 41% LG falham quando o
// automatico os escolhe, contra 6/14/9% das fontes com resolucao).
// Por que a fonte sai do automatico (0 = fica), na ordem em que o teste corre.
enum { MOT_FICA, MOT_EXCLUIDA, MOT_FILTRO, MOT_FORA_CACHE, MOT_INFORMATIVA, MOT_DECODER, MOT_MORTA, MOT_N };
static int motivoForaDoAuto(int i, const FonteFiltroConfig *filtro) {
  if (automaticaExcluida(i)) return MOT_EXCLUIDA;
  if (i < 0 || i >= n) return MOT_FICA;
  if (!canalFolha && (filtro ? !fontefiltro_permite(filtro, &lista[i].filtro) : !stream_filtro_permite(&lista[i]))) return MOT_FILTRO;
  if (!lista[i].filtro.naoVod && lista[i].foraCache) return MOT_FORA_CACHE;
  if (ehInformativa(&lista[i])) return MOT_INFORMATIVA;
  if (excedeDecoder(&lista[i])) return MOT_DECODER;
  if (fontesmortas_idade(&lista[i]) >= 0) return MOT_MORTA;
  return MOT_FICA;
}
static int foraDoAutoComFiltro(int i, const FonteFiltroConfig *filtro) { return motivoForaDoAuto(i, filtro) != MOT_FICA; }
static int foraDoAuto(int i) { return foraDoAutoComFiltro(i, NULL); }
int stream_automatico_disponivel(int indice) { return indice >= 0 && indice < n && !foraDoAuto(indice); }
long stream_vod_falhou_ha(int indice) { return indice >= 0 && indice < n ? fontesmortas_idade(&lista[indice]) : -1; }
void stream_vod_falhou(int indice) {
  if (indice >= 0 && indice < n) { fontesmortas_marcar(&lista[indice]); stream_automatico_excluir(indice); }
}
void stream_vod_tocou(int indice) {
  atomic_fetch_add(&folhaRevisao, 1);
  if (indice >= 0 && indice < n) fontesmortas_limpar(&lista[indice]);
}
int stream_automatico_excluir(int indice) {
  int resultado = 0;
  pthread_mutex_lock(&autoExclTrava);
  if (indice >= 0 && indice < n && !automaticaExcluidaSemTrava(indice) &&
      nAutomaticasExcluidas < AUTO_EXCL_MAX) {
    automaticasExcluidas[nAutomaticasExcluidas++] = indice;
    resultado = 1;
    atomic_fetch_add(&folhaRevisao, 1);
  }
  pthread_mutex_unlock(&autoExclTrava);
  return resultado;
}
// IRMAS DE UMA FONTE QUE O PLAYER NAO CONSEGUIU ABRIR. Nos logs do .tpk 1.6.0
// (10384, 10406, 10414, 10417) o automatico escolhia "4KHDHub 4K", o player
// dava ConnectionFailed, e as duas tentativas seguintes eram OUTROS links
// "4KHDHub 4K" do mesmo addon — que falhavam igual, e as tres vagas acabavam
// sem nunca chegar a outro provedor. Irma = mesmo addon e mesmo rotulo.
//
// SO EXCLUI SE SOBRAR OUTRA CANDIDATA. Com um addon so (Torrentio + debrid,
// onde todo link tem o mesmo nome) tirar as irmas zeraria a fila na primeira
// falha; ai fica o comportamento antigo, uma de cada vez.
// Devolve quantas sairam alem da propria.
static int mesmoAddon(const Stream *a, const Stream *b) {
  if (a->addonChave[0] || b->addonChave[0])
    return !strcmp(a->addonChave, b->addonChave);
  return !strcmp(a->provedor, b->provedor);
}
// Native routes identify the service explicitly; add-on labels identify
// their own debrid routes. Unknown labels stay scoped to that add-on.
static int debridDaFonte(const Stream *s) {
  if (s->debridServico > 0) return s->debridServico - 1;
  const char *tags[] = {"[RD", "[TB", "[PM", "[AD"};
  const char *names[] = {"Real-Debrid", "TorBox", "Premiumize", "AllDebrid"};
  for (int i = 0; i < DEBRID_N; i++)
    if (nv_res_tem(s->rotulo, tags[i]) || nv_res_tem(s->rotulo, names[i])) return i;
  return -1;
}
int stream_automatico_excluir_aviso(int indice) {
  int k = 0;
  pthread_mutex_lock(&verTrava);
  if (indice >= 0 && indice < n) {
    const Stream *s = &lista[indice];
    int servico = debridDaFonte(s);
    for (int i = 0; i < n; i++) {
      const Stream *outra = &lista[i];
      int mesma = s->debridServico > 0
          ? outra->debridServico == s->debridServico
          : !outra->debridServico && mesmoAddon(s, outra) && debridDaFonte(outra) == servico;
      if (mesma) k += stream_automatico_excluir(i);
    }
  }
  pthread_mutex_unlock(&verTrava);
  return k;
}
static int irma(int i, int indice) {
  return i != indice && mesmoAddon(&lista[i], &lista[indice]) &&
         !strcmp(lista[i].rotulo, lista[indice].rotulo);
}
int stream_automatico_excluir_irmas(int indice) {
  int i, k = 0, sobra = 0;
  pthread_mutex_lock(&verTrava);
  if (indice < 0 || indice >= n) { pthread_mutex_unlock(&verTrava); return 0; }
  for (i = 0; i < n && !sobra; i++)
    if (i != indice && !irma(i, indice) && !automaticaExcluida(i)) sobra = 1;
  if (sobra)
    for (i = 0; i < n; i++)
      if (irma(i, indice) && stream_automatico_excluir(i)) k++;
  pthread_mutex_unlock(&verTrava);
  return k;
}
void stream_folha_contexto(const char *s) { snprintf(contexto, sizeof contexto, "%s", s ? s : ""); }
static _Atomic int recarregarAndroid;
int stream_folha_recarregar(void) {
  if (atomic_exchange(&recarregarAndroid, 0)) recarregar = 1;
  int r = recarregar; recarregar = 0; return r;
}
void stream_folha_recarregar_externo(void) { atomic_store(&recarregarAndroid, 1); }

static int aberta = 0, foco = 0, escolha = -1;
static unsigned escolhaGeracao;
// JNI callbacks never mutate SDL-owned UI state directly.
static _Atomic int escolhaAndroid = -1;
static _Atomic unsigned escolhaAndroidGeracao;
static _Atomic int cancelarAndroid;
static _Atomic int androidSelectorAtivo;
static float anim = 0.0f, rolagem = 0.0f;
// Velocidade da mola de 2a ordem da rolagem (anim_mola2): partida macia e
// cauda exponencial, a MESMA curva que a home mede. A de 1a ordem que estava
// aqui partia na velocidade maxima e o primeiro quadro ja saltava 12%.
static float velRol = 0.0f;
#ifdef NV_TOUCH_UI
static ToqueRolagem toqueFontes, toqueFontesAbas;
static float toqueFontesAbasOffset;
static int toqueFontesRolar(const PonteiroRolagem *e) {
  int r;
  if (!aberta) return 0;
  r = toquerol_evento(e->eixoY ? &toqueFontes : &toqueFontesAbas, e);
  if (r && e->eixoY) velRol = 0.0f;
  return r;
}
#endif
// Linha do realce, em unidades de ITEM (2.4 = entre o terceiro e o quarto). O
// realce escorrega entre as linhas em vez de saltar: com o salto seco a folha
// parecia trocar de conteudo a cada tecla, e num D-pad e a continuidade do
// realce que diz "ainda e a mesma lista, voce so andou".


static int soP2P(const Stream *s);
// "E MP4?" tem UMA resposta (streams.h). O cartao da fonte e o anuncio ao video
// (app.c, video_definir_mp4) perguntavam cada um do seu jeito: o cartao olhava
// o rotulo, o video nao — e na C9 (2.0.3) um MP4 com ".mp4" so no rotulo
// (AIOStreams, URL sem extensao) mostrava MP4 e abria a tela/sonda do Dolby
// Vision em MKV.
int stream_e_mp4(const Stream *s) {
  if (!s) return 0;
  return s->mp4 || strstr(s->url, ".mp4") || strstr(s->rotulo, ".mp4");
}
static const char *containerDa(const Stream *s) {
  // "P2P": torrent que so o servidor de streaming toca. Sigla igual nas duas
  // linguas, como MP4/MKV.
  if (soP2P(s)) return "P2P";
  if (stream_e_mp4(s)) return "MP4";
  if (strstr(s->url, ".mkv") || strstr(s->arquivo, ".mkv") || strstr(s->descricao, ".mkv")) return "MKV";
  if (strstr(s->url, ".m3u8") || strstr(s->rotulo, "HLS")) return "HLS";
  // A CHAVE PASSA POR i18n AQUI, e nao no chamador. As outras tres devolucoes
  // sao siglas iguais nas duas linguas (MP4, MKV, HLS) e nao tem o que
  // traduzir; so esta e palavra. Ficava crua porque o chamador monta a linha
  // com snprintf e a varredura de i18n nao cobre valor de retorno de funcao —
  // apareceu na foto do album em ingles, com "ARQUIVO" no meio de "Sources",
  // "Reload" e "Automatic pick".
  return i18n("ARQUIVO");
}
static int soP2P(const Stream *s) {
  return !s->url[0] && s->infoHash[0] && !debrid_ativo() && p2p_ativo();
}

// #552: notWebReady so diz que o navegador nao toca (MKV, headers); os players
// nativos tocam a url http(s). So pede P2P o que nao tem url http ou aponta
// para um servidor de streaming local.
static int pedeP2P(const Stream *s) {
  if (!s->notWebReady) return 0;
  // infoHash sem url (Lumio): a conta de debrid o resolve, nao precisa de P2P.
  if (!s->url[0] && s->infoHash[0] && debrid_ativo()) return 0;
  const char *h = s->url, *end, *hostEnd;
  if (!strncasecmp(h, "http://", 7)) h += 7;
  else if (!strncasecmp(h, "https://", 8)) h += 8;
  else return 1;
  end = h + strcspn(h, "/?#");
  for (const char *p = h; p < end; p++)
    if (*p == '@') h = p + 1;
  int ipv6 = h < end && *h == '[';
  if (ipv6) {
    h++;
    hostEnd = memchr(h, ']', (size_t)(end - h));
    if (!hostEnd) return 1;
  } else {
    hostEnd = h + strcspn(h, ":/?#");
  }
  const char *port = hostEnd + ipv6;
  if (port < end) {
    if (*port++ != ':' || port == end) return 1;
    unsigned value = 0;
    for (; port < end; port++) {
      if (*port < '0' || *port > '9') return 1;
      value = value * 10 + (unsigned)(*port - '0');
      if (value > 65535) return 1;
    }
  }
  char host[256];
  size_t len = (size_t)(hostEnd - h);
  if (!len || len >= sizeof host) return 1;
  memcpy(host, h, len); host[len] = 0;
  if (ipv6) {
    struct in6_addr addr;
    static const unsigned char loopback[16] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1};
    return inet_pton(AF_INET6, host, &addr) != 1 ||
           !memcmp(&addr, loopback, sizeof loopback);
  }
  struct in_addr addr;
  return !strcasecmp(host, "localhost") ||
         (inet_pton(AF_INET, host, &addr) == 1 &&
          ((ntohl(addr.s_addr) >> 24) == 127 || addr.s_addr == 0));
}

static int fonteOferecida(const Stream *s) {
  return (!pedeP2P(s) || p2p_ativo()) &&
         (s->url[0] || debrid_ativo() || p2p_ativo());
}

static Uint32 recebidaEm;
static int temRecebidaEm;
// Torrents que a ultima lista jogou fora por falta de debrid: com 0 na lista e
// isto > 0, a causa da folha vazia e "falta conta de debrid", nao "os addons
// nao tem" (1.3.12: "145 torrents sem debrid descartados" e folha vazia).
static int descartadosSemDebrid;
// #505: subconjunto descartado por pedir P2P (notWebReady). Separado porque a
// causa muda: debrid nao o oferece — ligar uma conta nao o traz de volta.
static int descartadosP2P;
static struct { char nome[96]; int total, p2p; } descartadosAddon[ADDONS_MAX];
static int nDescartadosAddon;
static void contarDescartada(const Stream *s) {
  int p2p = pedeP2P(s), i;
  descartadosSemDebrid++; descartadosP2P += p2p;
  if (!s->provedor[0]) return;
  for (i = 0; i < nDescartadosAddon; i++)
    if (!strcmp(descartadosAddon[i].nome, s->provedor)) break;
  if (i == nDescartadosAddon) {
    if (i == ADDONS_MAX) return;
    memset(&descartadosAddon[i], 0, sizeof descartadosAddon[i]);
    snprintf(descartadosAddon[i].nome, sizeof descartadosAddon[i].nome, "%s", s->provedor);
    nDescartadosAddon++;
  }
  descartadosAddon[i].total++; descartadosAddon[i].p2p += p2p;
}
// #486: a dica "ligue o P2P" so e dita quando este pacote tem P2P. Perguntar o
// motor AQUI, no fio da tela, abriria a libnuvio_engine.so no .tpk (dlopen em
// p2pmotor.c, carregamento adiado de proposito); o trabalhador confere antes
// de enfileirar a resposta. A publicacao e a tela so leem o atomico.
static _Atomic int motorP2pParaDica;
void stream_preparar_dica_p2p(const Stream *l, int qtd) {
  if (!l || p2p_ativo() || ajustes_p2p_url()[0]) return;
  for (int i = 0; i < qtd; i++) {
    if (l[i].url[0] || !l[i].infoHash[0]) continue;
    atomic_store(&motorP2pParaDica, p2pmotor_disponivel());
    return;
  }
}

Uint32 stream_idade_ms(void) {
  return temRecebidaEm ? SDL_GetTicks() - recebidaEm : 0xFFFFFFFFu;
}

void stream_definir_lista(const Stream *l, int qtd) {
  stream_definir_lista_idade(l, qtd, 0);
}

static int selosPacoteDa(Stream *s);
static void selosAgendar(int ini, int qtd);
static void textoAddonLimpar(void);
void stream_definir_lista_idade(const Stream *l, int qtd, Uint32 idade) {
  if (streamAlvoRecusado && l && qtd>0) return;
  // A different target/account may replace the list while a reload is staged.
  // The first *fresh* batch clears retained cards before entering FRESH.
  if (p3Reload.phase == NV_P3_RELOAD_RETAINED && !p3Replacing) p3ReloadAbort();
  int i, k = 0;
  Stream *nova = l && qtd > 0 ? malloc(sizeof(Stream) * (size_t)qtd) : NULL;
  if (l && qtd > 0 && !nova) return;
  // Torrent sem url so fica se ha debrid para resolve-lo; senao seria uma linha
  // que nunca toca (shouldListStream do web). O servidor P2P experimental
  // (p2p.h) tambem o resolve, e so quando ligado.
  for (i = 0; i < qtd && nova; i++)
    if (fonteOferecida(&l[i])) nova[k++] = l[i];
  if (nova && qtd - k) printf("[fonte] %d fontes indisponiveis descartadas\n", qtd - k);
  descartadosSemDebrid = 0;
  descartadosP2P = 0;
  nDescartadosAddon = 0;
  for (i = 0; i < qtd && nova; i++)
    // #505: tambem o notWebReady, que pede P2P — a folha vazia tem de dizer
    // "ligue o P2P", nunca fingir que o addon nao mandou nada.
    if (!fonteOferecida(&l[i])) contarDescartada(&l[i]);
  for (i = 0; i < k && nova; i++) { nova[i].selosPacoteVer = 0; filtroCompletar(&nova[i]); filtroEscopo(&nova[i]); }   // os selos saem do fio de fundo (selosAgendar)
  pthread_mutex_lock(&verTrava);
  free(lista); lista = nova; n = nova ? k : 0; atual = -1;
  textoAddonLimpar();
  fitN = 0; // raw identities have been replaced; preserve an open snapshot
  free(chave); free(exib); chave = NULL; exib = NULL;
  if (n > 0) {
    chave = malloc(sizeof *chave * (size_t)n);
    exib = malloc(sizeof *exib * (size_t)n);
    if (!chave || !exib) { free(chave); free(exib); chave = NULL; exib = NULL; }
    else for (i = 0; i < n; i++) { chave[i] = (unsigned)i; exib[i] = i; }
  }
  recebidaEm = SDL_GetTicks() - idade;
  temRecebidaEm = 1;
  listaGeracao++;
  atomic_fetch_add(&folhaRevisao, 1);
  cancelarConferenciasSemTrava();
  pthread_mutex_unlock(&verTrava);
#ifndef NV_ANDROID
  selosAgendar(0, n);
#endif
  pthread_mutex_lock(&autoExclTrava);
  nAutomaticasExcluidas = 0;
  memset(decoderFalhaAltura, 0, sizeof decoderFalhaAltura);
  pthread_mutex_unlock(&autoExclTrava);
  // LISTA NOVA, INDICE VELHO NAO VALE. A preferida e uma posicao na lista
  // ANTERIOR; mantida, ela apontaria para outra fonte do episodio seguinte —
  // o tipo de defeito que toca a coisa errada sem nenhum erro no log.
  preferida = -1;
  foco = 0;
  // A LISTA HERDA O CARIMBO DO PEDIDO (issue #101). Quem publica e addons.c,
  // que so conhece o alvo DELE — e o dele pode ja estar obsoleto quando a
  // resposta chega. O carimbo vem de quem pediu, em app.c, e e ele que permite
  // a qualquer consumidor perguntar "esta lista e do episodio que eu quero?".
  snprintf(alvoLista, sizeof alvoLista, "%s", alvoPedido);
}

void stream_invalidar(const char *porque) {
  p3ReloadAbort();
  if (n > 0) {
    printf("[fonte] %d fontes de %s descartadas: %s\n", n,
           alvoLista[0] ? alvoLista : "(sem alvo)", porque ? porque : "");
    fflush(stdout);
  }
  stream_definir_lista(NULL, 0);
  alvoLista[0] = 0;
}

static int filtrado(int linha);
static int nOrdem, focoFixo = -1;
static float *linhaY, focoFixoY;
// #205: indice que um fio de conferencia acabou de achar fora do cache; o fio
// da UI consome e prende o foco se for a carta em foco. Atomico porque a
// conferencia paralela roda fora do fio da UI.
static _Atomic int foraCacheFoco = -1;
static void atualizarProvedores(void);
static void abrirBuscaFolha(void);
static void filtroSelecionar(int novo);
static int aberta, foco, grupo;
static float rolagem, velRol;
static int folhaNavegou; // The first configured addon wins until the user navigates.
static int folhaReloadTopo; // Explicit All reload owns first-row focus until navigation.
// Results arrive before the renderer below; focus state must be declared here.
static float abreFoco = 1.0f, abreAnt;
static int linhaAnt = -1, focoVisto = -1;
// Native stream search. The query is applied during the existing list build,
// so drawing and navigation still visit only visible rows.
static char folhaBusca[TECLADO_MAX + 1];
static float buscaAnim;
// TV addon strip: All stays pinned while provider chips glide underneath it.
static float provChipOffset, provChipVel, provChipTarget;
// A highlighted addon chip is not necessarily the active addon filter.
// A provider's remembered stream follows its identity when tabs reorder.
static int abaFoco;
typedef struct {
  char nome[96], chave[FONTEFALHA_CHAVE];
  uint64_t fonteId;
  float offset;
  int usado, valido, indice, linha;
} FolhaMemoria;
static FolhaMemoria memoriasAba[13];
static void memoriaFolhaGuardar(void);
static void memoriaFolhaRestaurar(void);
static void memoriaFolhaPrimeiro(void);
static FolhaMemoria *memoriaFolhaDaAba(int aba);
static uint64_t memoriaFolhaId(const Stream *s);

// Q31–Q33: retain a frozen *display* list during a same-target refresh, but
// never let a retained card open playback. Source ownership is a generation,
// not an array index; focus is restored from exact release provenance.
static Stream p3FocusSource;
static Stream p3PreferredSource, p3PlayingSource;
static int p3FocusSaved, p3RestorePending;
static int p3PreferredSaved, p3PlayingSaved;
static char p3AddonKey[FONTEFALHA_CHAVE], p3AddonName[96];
static float p3ScrollSaved;
static void p3ReloadAbort(void) {
  pthread_mutex_lock(&verTrava);
  nv_p3_reload_finish(&p3Reload);
  pthread_mutex_unlock(&verTrava);
  p3FocusSaved = p3RestorePending = 0;
  p3PreferredSaved = p3PlayingSaved = 0;
  p3AddonKey[0] = p3AddonName[0] = 0;
}
void stream_recarregar_primeira(void) {
  if (p3Reload.phase != NV_P3_RELOAD_RETAINED) return;
  // Keep RETAINED throughout list clearing. External Android selection holds
  // verTrava; it must never observe FRESH while an old card still exists.
  // D-pad navigation during reload may have moved to a different old release
  // or addon; capture that last intentional focus before retiring the cards.
  p3CapturarFocoAtual();
  p3Replacing = 1;
  stream_definir_lista(NULL, 0);
  p3Replacing = 0;
  pthread_mutex_lock(&verTrava);
  nv_p3_reload_first(&p3Reload);
  pthread_mutex_unlock(&verTrava);
}
void stream_recarregar_concluir(void) {
  if (p3Reload.phase == NV_P3_RELOAD_RETAINED)
    stream_recarregar_primeira(); // real empty/failure, never leave stale cards playable
  pthread_mutex_lock(&verTrava);
  nv_p3_reload_finish(&p3Reload);
  atomic_fetch_add(&folhaRevisao, 1);
  pthread_mutex_unlock(&verTrava);
}
int stream_recarregar_retendo(void) {
  return p3Reload.phase == NV_P3_RELOAD_RETAINED;
}

void stream_lista_acrescentar(const Stream *l, int qtd, int ordemAddon) {
  if (streamAlvoRecusado) return;
  int i, k = 0, focoIdx = -1, linhaAntes = -1, total;
  Stream *nova, *tmp;
  unsigned *c2;
  int *e2;
  if (!l || qtd <= 0) return;
  nova = malloc(sizeof(Stream) * (size_t)qtd);
  if (!nova) return;
  for (i = 0; i < qtd; i++)
    if (fonteOferecida(&l[i])) nova[k++] = l[i];
  if (qtd - k) printf("[fonte] %d fontes indisponiveis descartadas\n", qtd - k);
  for (i = 0; i < qtd; i++)
    if (!fonteOferecida(&l[i])) contarDescartada(&l[i]);   // #505: idem
  if (!k) { free(nova); return; }
  for (i = 0; i < k; i++) { nova[i].selosPacoteVer = 0; filtroCompletar(&nova[i]); filtroEscopo(&nova[i]); }
  // O CARTAO EM FOCO E O QUE FICA PARADO. Guardado pelo indice da lista (que
  // nao muda), e nao pela linha (que muda quando entra coisa acima).
  if (aberta && grupo == 1 && n > 0 && folhaNavegou) {
    linhaAntes = foco;
    focoIdx = focoFixo >= 0 ? focoFixo : filtrado(foco);
    if (focoIdx < 0) linhaAntes = -1;
  }
  pthread_mutex_lock(&verTrava);
  total = n + k;
  tmp = realloc(lista, sizeof(Stream) * (size_t)total);
  c2 = realloc(chave, sizeof *c2 * (size_t)total);
  e2 = realloc(exib, sizeof *e2 * (size_t)total);
  if (tmp) lista = tmp;
  if (c2) chave = c2;
  if (e2) exib = e2;
  if (!tmp || !c2 || !e2) {
    pthread_mutex_unlock(&verTrava);
    free(nova);
    printf("[fonte] memoria insuficiente para %d fontes\n", k);
    return;
  }
  memcpy(lista + n, nova, sizeof(Stream) * (size_t)k);
  for (i = 0; i < k; i++)
    chave[n + i] = ((unsigned)(ordemAddon < 0 ? 0 : ordemAddon) << 16) | (unsigned)(i & 0xFFFF);
  // Insercao ordenada das novas em `exib`: as de antes ja estao em ordem, e
  // uma nova entra depois de toda chave menor OU IGUAL (estavel).
  for (i = 0; i < k; i++) {
    int idx = n + i, pos = n + i;
    while (pos > 0 && chave[exib[pos - 1]] > chave[idx]) { exib[pos] = exib[pos - 1]; pos--; }
    exib[pos] = idx;
  }
  n = total;
  atomic_fetch_add(&folhaRevisao, 1);
  if (!temRecebidaEm) { recebidaEm = SDL_GetTicks(); temRecebidaEm = 1; }
  pthread_mutex_unlock(&verTrava);
#ifndef NV_ANDROID
  selosAgendar(total - k, k);
#endif
  free(nova);
  printf("[fonte] +%d de %s (lista com %d)\n", k, l[0].provedor, n);
  fflush(stdout);
  if (aberta) atualizarProvedores();
  // A linha em foco muda de lugar quando entra fonte acima dela (os grupos tem
  // altura variavel): guardada aqui e reposta no proximo montar().
  if (aberta && (!folhaNavegou || folhaReloadTopo)) {
    // Keep the logical first row at the top as earlier configured addons arrive.
    foco=0; focoVisto=0; linhaAnt=-1; abreFoco=1.0f; abreAnt=0.0f;
    focoFixo=-1; rolagem=0.0f; velRol=0.0f;
  } else if(focoIdx>=0) {
    if (focoFixo<0) focoFixoY=linhaAntes<nOrdem?linhaTopo(linhaAntes):0;
    focoFixo=focoIdx;
  }
}

int stream_ordem_addon(int i) {
  return i >= 0 && i < n && chave ? (int)(chave[i] >> 16) : 0;
}

int stream_n(void) {
  return n;
}

const Stream *stream_item(int i) {
  return i >= 0 && i < n ? &lista[i] : NULL;
}

/*
 * A Kotlin selector must never retain pointers into lista[]. Add-on workers
 * can realloc that array while the screen is open. Copy only display metadata
 * while holding verTrava, then serialize the owned copy after releasing it.
 */
typedef struct {
  int index, addonOrdem, altura, dolbyVision, dolbyAtmos, av1, mp4, fileIdx, temUrl;
  unsigned long long badges, tamanhoBytes;
  long tamanhoMB;
  char rotulo[192], provedor[96], addonChave[FONTEFALHA_CHAVE], descricao[2048], arquivo[512];
  char infoHash[48], audioIdiomas[512], legendaIdiomas[512];
} StreamUiItem;

typedef struct { char *dados; size_t usado, capacidade; int falhou; } StreamUiJson;
static void streamUiContext(StreamUiJson *b);
static void streamUiProviders(StreamUiJson *b);

static void streamUiJsonReservar(StreamUiJson *b, size_t extra) {
  size_t precisa;
  char *novo;
  if (b->falhou || extra > SIZE_MAX - b->usado - 1) { b->falhou = 1; return; }
  precisa = b->usado + extra + 1;
  if (precisa <= b->capacidade) return;
  size_t cap = b->capacidade ? b->capacidade : 1024;
  while (cap < precisa) {
    if (cap > SIZE_MAX / 2) { cap = precisa; break; }
    cap *= 2;
  }
  novo = realloc(b->dados, cap);
  if (!novo) { b->falhou = 1; return; }
  b->dados = novo; b->capacidade = cap;
}

static void streamUiJsonBytes(StreamUiJson *b, const char *s, size_t n) {
  streamUiJsonReservar(b, n);
  if (b->falhou) return;
  memcpy(b->dados + b->usado, s, n);
  b->usado += n;
  b->dados[b->usado] = 0;
}

static void streamUiJsonRaw(StreamUiJson *b, const char *s) {
  streamUiJsonBytes(b, s, strlen(s));
}

static void streamUiJsonString(StreamUiJson *b, const char *s) {
  const unsigned char *p = (const unsigned char *)(s ? s : "");
  streamUiJsonRaw(b, "\"");
  while (*p && !b->falhou) {
    char escape[7];
    switch (*p) {
      case '"': streamUiJsonRaw(b, "\\\""); break;
      case '\\': streamUiJsonRaw(b, "\\\\"); break;
      case '\b': streamUiJsonRaw(b, "\\b"); break;
      case '\f': streamUiJsonRaw(b, "\\f"); break;
      case '\n': streamUiJsonRaw(b, "\\n"); break;
      case '\r': streamUiJsonRaw(b, "\\r"); break;
      case '\t': streamUiJsonRaw(b, "\\t"); break;
      default:
        if (*p < 0x20) {
          snprintf(escape, sizeof escape, "\\u%04x", (unsigned)*p);
          streamUiJsonRaw(b, escape);
        } else {
          streamUiJsonBytes(b, (const char *)p, 1);
        }
    }
    p++;
  }
  streamUiJsonRaw(b, "\"");
}

static void streamUiJsonFormat(StreamUiJson *b, const char *fmt, ...) {
  va_list ap, cp;
  int nfmt;
  va_start(ap, fmt);
  va_copy(cp, ap);
  nfmt = vsnprintf(NULL, 0, fmt, cp);
  va_end(cp);
  if (nfmt < 0) { va_end(ap); b->falhou = 1; return; }
  streamUiJsonReservar(b, (size_t)nfmt);
  if (!b->falhou) {
    vsnprintf(b->dados + b->usado, b->capacidade - b->usado, fmt, ap);
    b->usado += (size_t)nfmt;
  }
  va_end(ap);
}

char *stream_ui_snapshot_json(void) {
  StreamUiItem *itens = NULL;
  StreamUiJson b = {0};
  int qtd;
  unsigned geracao, revisao;
  pthread_mutex_lock(&verTrava);
  qtd = n;
  geracao = listaGeracao;
  revisao = atomic_load(&folhaRevisao);
  if (qtd > 0) itens = calloc((size_t)qtd, sizeof *itens);
  if (qtd > 0 && !itens) {
    pthread_mutex_unlock(&verTrava);
    return NULL;
  }
  for (int k = 0; k < qtd; k++) {
    int i = k; /* lista[] is protected here; exib[] belongs to the SDL UI thread. */
    const Stream *s;
    if (i < 0 || i >= n) continue;
    s = &lista[i];
    itens[k].index = i;
    itens[k].addonOrdem = stream_ordem_addon(i);
    snprintf(itens[k].rotulo, sizeof itens[k].rotulo, "%s", s->rotulo);
    snprintf(itens[k].provedor, sizeof itens[k].provedor, "%s", s->provedor);
    snprintf(itens[k].addonChave, sizeof itens[k].addonChave, "%s", s->addonChave);
    snprintf(itens[k].descricao, sizeof itens[k].descricao, "%s", s->descricao);
    snprintf(itens[k].arquivo, sizeof itens[k].arquivo, "%s", s->arquivo);
    snprintf(itens[k].infoHash, sizeof itens[k].infoHash, "%s", s->infoHash);
    snprintf(itens[k].audioIdiomas, sizeof itens[k].audioIdiomas, "%s", s->audioIdiomas);
    snprintf(itens[k].legendaIdiomas, sizeof itens[k].legendaIdiomas, "%s", s->legendaIdiomas);
    itens[k].altura = s->altura;
    itens[k].dolbyVision = s->dolbyVision;
    itens[k].dolbyAtmos = s->dolbyAtmos;
    itens[k].av1 = s->av1;
    itens[k].mp4 = s->mp4;
    itens[k].fileIdx = s->fileIdx;
    itens[k].temUrl = s->url[0] != 0;
    itens[k].badges = (unsigned long long)s->badges;
    itens[k].tamanhoBytes = (unsigned long long)s->tamanhoBytes;
    itens[k].tamanhoMB = s->tamanhoMB;
  }
  pthread_mutex_unlock(&verTrava);

  streamUiJsonFormat(&b, "{\"generation\":%u,\"revision\":%u,", geracao, revisao);
  streamUiContext(&b);
  streamUiProviders(&b);
  streamUiJsonRaw(&b, ",\"streams\":[");
  for (int i = 0; i < qtd && !b.falhou; i++) {
    if (i) streamUiJsonRaw(&b, ",");
    streamUiJsonFormat(&b, "{\"index\":%d,\"addonOrder\":%d,\"height\":%d,\"dolbyVision\":%d,"
      "\"dolbyAtmos\":%d,\"av1\":%d,\"mp4\":%d,\"fileIdx\":%d,\"hasUrl\":%s,"
      "\"badges\":%llu,\"sizeBytes\":%llu,\"sizeMB\":%ld,\"name\":",
      itens[i].index, itens[i].addonOrdem, itens[i].altura, itens[i].dolbyVision, itens[i].dolbyAtmos,
      itens[i].av1, itens[i].mp4, itens[i].fileIdx, itens[i].temUrl ? "true" : "false",
      itens[i].badges, itens[i].tamanhoBytes, itens[i].tamanhoMB);
    streamUiJsonString(&b, itens[i].rotulo);
    streamUiJsonRaw(&b, ",\"provider\":"); streamUiJsonString(&b, itens[i].provedor);
    streamUiJsonRaw(&b, ",\"addonKey\":"); streamUiJsonString(&b, itens[i].addonChave);
    streamUiJsonRaw(&b, ",\"description\":"); streamUiJsonString(&b, itens[i].descricao);
    streamUiJsonRaw(&b, ",\"filename\":"); streamUiJsonString(&b, itens[i].arquivo);
    streamUiJsonRaw(&b, ",\"infoHash\":"); streamUiJsonString(&b, itens[i].infoHash);
    streamUiJsonRaw(&b, ",\"audioLanguages\":"); streamUiJsonString(&b, itens[i].audioIdiomas);
    streamUiJsonRaw(&b, ",\"subtitleLanguages\":"); streamUiJsonString(&b, itens[i].legendaIdiomas);
    streamUiJsonRaw(&b, "}");
  }
  streamUiJsonRaw(&b, "]}");
  free(itens);
  if (b.falhou) { free(b.dados); return NULL; }
  return b.dados;
}

uint64_t stream_ui_revision(void) {
  unsigned geracao, revisao;
  pthread_mutex_lock(&verTrava);
  geracao = listaGeracao;
  revisao = atomic_load(&folhaRevisao);
  pthread_mutex_unlock(&verTrava);
  return ((uint64_t)geracao << 32) | (uint64_t)revisao;
}

// Pontuacao da regra do dono, do mais forte para o mais fraco:
//   MP4 4K Dolby Vision  >  4K Dolby Vision (qualquer container)
//   >  4K  >  Dolby Vision  >  resolucao  >  ordem de chegada
//
// Somar pesos em vez de comparar campo a campo deixa a regra num lugar so e
// legivel: mudar a preferencia e mexer num numero, nao reescrever um encadeado
// de ifs onde a ordem das comparacoes vira a regra escondida.
// TETO DE QUALIDADE ESCOLHIDO EM AJUSTES, que ate agora nao valia nada.
//
// "Qualidade maxima" (Automatica / 4K / 1080p / 720p) era gravada, sincronizada
// com a conta e lida por NINGUEM: `ajustes_qualidade()` nao tinha consumidor na
// escolha de fonte. Quem punha 1080p continuava abrindo a fonte 4K — inclusive
// em canal ao vivo, onde a 4K e a primeira da lista do addon e, numa conexao
// que nao a sustenta, ela e justamente a que demora ou nem abre.
//
// Devolve 0 para "sem teto".
static int alturaMax(void) {
  const char *q = ajustes_qualidade();
  if (!q || !q[0]) return 0;
  if (!strcmp(q, "4K"))    return 2160;
  if (!strcmp(q, "1080p")) return 1080;
  if (!strcmp(q, "720p"))  return 720;
  return 0;                                  // "Automatica"
}

// 1 quando a fonte cabe no teto. Fonte SEM altura declarada cabe: a maioria dos
// canais nao diz resolucao nenhuma, e recusar o que nao se sabe deixaria a
// pessoa sem fonte por causa de um campo que o addon nao preencheu.
static int cabeNaAltura(const Stream *s) {
  int teto = alturaMax();
  return !teto || !s->altura || s->altura <= teto;
}

#ifdef NV_VIDAA
// TABELA DE REGRAS DA VIDAA (Hisense) -----------------------------------------
//
// Fonte: medicoes de TERCEIROS contra o navegador dela (NoobyGains /
// stremio-vidaa-tv), NAO VERIFICADAS neste aparelho — trocar os pesos aqui
// se a VIDAA de verdade discordar. Aplicada DEPOIS da tabela da LG (logo
// acima, no corpo de pontos()) e forte o bastante para reverter qualquer
// bonus que aquela tabela ja tenha somado — a VIDAA discorda da LG em pelo
// menos um ponto (DV em MP4), entao nao da para so ACRESCENTAR regras.
//
//   - DV EM MP4 TRAVA O NAVEGADOR da VIDAA — o oposto exato da LG (onde MP4 e
//     o container que toca DV de verdade, ver o comentario grande acima).
//     Penalidade forte o bastante para anular os +100000/+10000 que a tabela
//     de cima ja somou para esta mesma combinacao.
//   - DV EM MKV continua com bonus: e a LG que rebaixa DV em MKV para HDR10,
//     nao a VIDAA — nao ha motivo medido para penalizar aqui.
//   - AV1 nao decodifica (nem hardware nem software no navegador dela).
//   - ACIMA DE 4K da tela preta.
//   - http:// NA URL DO STREAM e conteudo misto — a pagina da VIDAA e https
//     (rede.c ja reescreve para o proxy quando da, mas a pontuacao nao deve
//     favorecer uma fonte que so toca as custas de um desvio).
//   - MP4 SEM DV e o container que o <video> HTML5 toca com mais
//     confiabilidade: bonus leve, so para desempatar MP4 x MKV equivalentes.
typedef struct { const char *nome; int (*bate)(const Stream *s); long pontos; } RegraVidaa;
static int rvDvMp4(const Stream *s)     { return s->mp4 && s->dolbyVision; }
static int rvDvMkv(const Stream *s)     { return !s->mp4 && s->dolbyVision; }
static int rvAv1(const Stream *s)       { return s->av1; }
static int rvAcimaDe4k(const Stream *s) { return s->altura > 2160; }
static int rvHttp(const Stream *s)      { return !strncmp(s->url, "http://", 7); }
static int rvMp4SemDv(const Stream *s)  { return s->mp4 && !s->dolbyVision; }
static const RegraVidaa REGRAS_VIDAA[] = {
  { "dv-em-mp4 trava o navegador",  rvDvMp4,     -200000 },
  { "dv-em-mkv ok nesta tv",        rvDvMkv,        10000 },
  { "av1 nao decodifica",           rvAv1,        -150000 },
  { "acima de 4k da tela preta",    rvAcimaDe4k,  -150000 },
  { "http:// e conteudo misto",     rvHttp,       -150000 },
  { "mp4 sem dv e mais confiavel",  rvMp4SemDv,      3000 },
};
#define N_REGRAS_VIDAA (sizeof REGRAS_VIDAA / sizeof REGRAS_VIDAA[0])
#endif
// FAIXA DE TAMANHO DA ESCOLHA AUTOMATICA (Ajustes > Reproducao > Imagem e som:
// "Tamanho maximo" / "Tamanho minimo", em GB). Pedido de quem tem franquia de
// dados curta: o automatico so pega arquivo dentro da faixa. Mesma regra do
// teto de qualidade — preferencia, nao filtro: fora da faixa vai para o fim da
// fila (cabeNoTeto), e se so ha fonte fora dela a melhor ainda toca.
// Tamanho DESCONHECIDO cabe (como altura desconhecida). Bytes exatos do addon
// mandam; sem eles vale o tamanho em MB lido do texto. 1 GB = 1024 MB.
// MINIMO MAIOR QUE O MAXIMO: o minimo e ignorado (vale so o maximo), porque
// uma faixa vazia deixaria TODA fonte "fora" e o maximo e o pedido que protege
// a franquia. Devolve 0 (cabe) / 1 (acima do maximo) / 2 (abaixo do minimo).
static unsigned long long tamanhoMBFonte(const Stream *s) {
  if (s->tamanhoBytes) return s->tamanhoBytes >> 20;
  return s->tamanhoMB > 0 ? (unsigned long long)s->tamanhoMB : 0;
}
static int foraDaFaixaTamanho(const Stream *s) {
  int max = ajustes_tamanho_max_gb(), min = ajustes_tamanho_min_gb();
  unsigned long long mb = tamanhoMBFonte(s);
  if (!mb) return 0;
  if (max && min > max) min = 0;
  if (max && mb > (unsigned long long)max * 1024) return 1;
  if (min && mb < (unsigned long long)min * 1024) return 2;
  return 0;
}
static int cabeNoTeto(const Stream *s) {
  if (s->filtro.naoVod) return 1;
  return cabeNaAltura(s) && !foraDaFaixaTamanho(s);
}
/* #618: explicit add-on order bypasses soft quality priorities, not filters. */
static int ordemDoAddon(void) { return ajustes_fonte_prioridade() == 3; }
static int acimaDoTetoAuto(const Stream *s) { return !ordemDoAddon() && !cabeNoTeto(s); }

// PLUGIN / EMBED (R9, 04/10). Fonte de scraper QuickJS (MegaEmbed etc.): o
// bingeGroup que o adaptador de plugins poe e "nuvio-plugin|<id>|<q>". A
// resolucao que ela anuncia e o rotulo do embed, nunca medida, e o link e de
// hospedagem de terceiros. Nos logs da C9 (build 178dc061) o rotulo
// "MegaEmbed - 1080" liderava a lista de addon/debrid: pontos() nao conhecia a
// ORIGEM da fonte e ainda dava +5000 ao MP4 (os embeds sao MP4).
static int ehPlugin(const Stream *s) {
  return !strncmp(s->bingeGroup, "nuvio-plugin|", 13);
}

// StreamFit no automatico (R9): so uma fonte MEDIDA como pesada demais para a
// conexao desce. Exige o mesmo que a folha exige — bytes exatos, duracao real
// do alvo, janela de medida fresca no host final — e portanto sem medida, sem
// tamanho ou sem duracao a resposta e "nao sei" e a qualidade manda.
// Nunca chama a fonte de metadados (so a UI a chama): usa a duracao ja
// guardada em fitDur.
static pthread_mutex_t autoFotoTrava = PTHREAD_MUTEX_INITIALIZER;
static StreamfitFoto autoFoto;
static uint64_t autoFotoMs;
static StreamfitResultado fitAutoResultadoAlvo(const Stream *s, const char *alvo) {
  StreamfitResultado r = {0};
  uint64_t agora = streamfit_agora_ms();
  double seg = 0;
  if (!s->tamanhoBytes) { r.razao = SF_SEM_TAMANHO; return r; }
  pthread_mutex_lock(&fitMetaTrava);
  if (!alvo) alvo = alvoLista;
  if (alvo[0])
    for (int i = 0; i < FIT_DUR_SLOTS; i++)
      if (!strcmp(fitDur[i].alvo, alvo)) {
        seg = fitDur[i].midiaSeg ? fitDur[i].midiaSeg : fitDur[i].metaSeg;
        break;
      }
  pthread_mutex_unlock(&fitMetaTrava);
  pthread_mutex_lock(&autoFotoTrava);
  if (!autoFotoMs || agora < autoFotoMs || agora - autoFotoMs > 200) {
    streamfit_foto(&autoFoto, agora);
    autoFotoMs = agora;
  }
  streamfit_classificar(&autoFoto, s->url, s->tamanhoBytes, seg, &r);
  pthread_mutex_unlock(&autoFotoTrava);
  return r;
}
static StreamfitResultado fitAutoResultado(const Stream *s) {
  return fitAutoResultadoAlvo(s, NULL);
}
static int fitPesadaAutoAlvo(const Stream *s, const char *alvo) {
  // Com a folha aberta vale a classe congelada dela (o selo "Melhor" nao muda
  // de linha por uma medida que chegou com a folha na tela).
  if (!alvo && aberta && fitClasses && s >= lista && s < lista + n && (int)(s - lista) < fitN)
    return fitClasses[s - lista] == SF_PESADA;
  return fitAutoResultadoAlvo(s, alvo).classe == SF_PESADA;
}

// CAPACIDADE DA TELA (R9b). Nenhuma plataforma sabe responder ANTES de tocar se
// a TV mostra HDR/Dolby Vision (video_tem_dolby_vision so existe com o
// pipeline aberto), entao o padrao e -1 = desconhecido, e desconhecido NAO
// penaliza: so um 0 explicito tira o formato da conta.
static int telaHdr = -1, telaDv = -1;
void stream_definir_tela(int hdr, int dv) { telaHdr = hdr; telaDv = dv; }

static int acha(const char *t, const char *termo) {
  size_t n = strlen(termo);
  for (; *t; t++) if (!strncasecmp(t, termo, n)) return 1;
  return 0;
}

void stream_definir_decoder4k(int hevc, int avc, int vp9, int av1) {
  pthread_mutex_lock(&autoExclTrava);
  decoder4k[0] = hevc; decoder4k[1] = avc; decoder4k[2] = vp9; decoder4k[3] = av1;
  pthread_mutex_unlock(&autoExclTrava);
}
static int codecDaFonte(const Stream *s) {
  uint64_t b = s->badges | badges_detectar(s->rotulo) |
               badges_detectar(s->descricao) | badges_detectar(s->arquivo);
  if (b & badges_bit("co-av1")) return 3;
  if (b & badges_bit("co-x265")) return 0;
  if (b & badges_bit("co-x264")) return 1;
  const char *c[] = { s->rotulo, s->descricao, s->arquivo };
  for (int i = 0; i < 3; i++) {
    if (acha(c[i], "vp9") || acha(c[i], "vp09")) return 2;
    if (acha(c[i], "avc1")) return 1;
    if (acha(c[i], "av01")) return 3;
  }
  return -1; // Sem codec anunciado, nao ha evidencia para bloquear uma familia.
}
static int excedeDecoder(const Stream *s) {
  int c, r;
  if (s->altura <= 0) return 0;
  pthread_mutex_lock(&autoExclTrava);
  r = 0;
  for (int i = 0; i < 4; i++) r |= decoder4k[i] == 0 || decoderFalhaAltura[i] != 0;
  pthread_mutex_unlock(&autoExclTrava);
  if (!r) return 0;
  c = codecDaFonte(s);
  if (c < 0) return 0;
  pthread_mutex_lock(&autoExclTrava);
  r = (s->altura >= 2160 && decoder4k[c] == 0) || (decoderFalhaAltura[c] && s->altura >= decoderFalhaAltura[c]);
  pthread_mutex_unlock(&autoExclTrava);
  return r;
}
void stream_automatico_erro_decoder(int indice, int codigo, int renderer) {
  if (codigo != 4001 && codigo != 4003 && codigo != 4004 && codigo != 4005) return;
  // Renderer 0 = video, 1 = audio, 2/qualquer outro = desconhecido. Erros de
  // audio (EAC3/AC4 sem suporte) nao sao de codec de video: o caminho de
  // bloqueio por codec nao pode morder uma fonte HEVC 4K porque o EAC3 dela
  // falhou. O video_android.c so repassa o codigo se for renderer de video;
  // aqui o parametro explicito e a defesa em profundidade para futuros
  // chamadores (e o teste C, que nao liga o video_android.c).
  if (renderer != 0) {
    printf("[fonte] decoder: erro %d no renderer %d ignorado para codec de video (fonte %d)\n",
           codigo, renderer, indice);
    return;
  }
  pthread_mutex_lock(&verTrava);
  if (indice >= 0 && indice < n && lista[indice].altura > 0) {
    int c = codecDaFonte(&lista[indice]), h = lista[indice].altura;
    if (c < 0) { pthread_mutex_unlock(&verTrava); return; }
    pthread_mutex_lock(&autoExclTrava);
    if (!decoderFalhaAltura[c] || h < decoderFalhaAltura[c]) decoderFalhaAltura[c] = h;
    pthread_mutex_unlock(&autoExclTrava);
    printf("[fonte] decoder: erro %d, automatico evita codec=%d a partir de %dp nesta lista\n", codigo, c, h);
  }
  pthread_mutex_unlock(&verTrava);
}

// Perfil 8 declarado (ou camada base HDR10 marcada): a base HDR10 toca em tela
// sem Dolby Vision. Sem nenhuma das duas o perfil e desconhecido.
static int perfil8(const Stream *s) {
  const char *c[3] = { s->rotulo, s->descricao, s->arquivo };
  if (badges_fonte_hdr_marca(s->badges) >= 0) return 1;
  for (int i = 0; i < 3; i++)
    if (acha(c[i], "profile 8") || acha(c[i], "profile8") || acha(c[i], "dvhe.08") ||
        acha(c[i], "dvh1.08") || acha(c[i], "hdr10")) return 1;
  return 0;
}
static int perfil5(const Stream *s) {
  const char *c[3] = { s->rotulo, s->descricao, s->arquivo };
  for (int i = 0; i < 3; i++)
    if (acha(c[i], "profile 5") || acha(c[i], "profile5") || acha(c[i], "dvhe.05")) return 1;
  return 0;
}

#ifndef NV_STREAMS_LG
#if !defined(NV_ANDROID) && !defined(NV_TPK) && !defined(__EMSCRIPTEN__) && !defined(NV_LINUX_DESKTOP)
#define NV_STREAMS_LG 1
#else
#define NV_STREAMS_LG 0
#endif
#endif
// Nivel de HDR que a fonte ENTREGA nesta TV: 4 Dolby Vision, 3 HDR10+, 2 HDR10,
// 1 HDR generico/HLG, 0 SDR. Antes disto o HDR nem existia na pontuacao (so o
// DV em MP4), e as duas opcoes de Ajustes "Dolby Vision"/"Dolby Atmos" nao
// eram lidas por ninguem. DV so conta ligado em Ajustes, em tela que o aceita e
// onde o container toca (MP4; no Android qualquer um — na LG o MKV cai em
// HDR10, medido). Perfil 5 nao tem camada base HDR10: fora de TV Dolby Vision
// sai com cor errada, entao fica ABAIXO do HDR10.
static int nivelHdr(const Stream *s) {
  int flag = badges_fonte_hdr_marca(s->badges), nivel = 0;
  if (telaHdr == 0) return 0;
  if (flag == FMT_HDR10P) nivel = 3;
  else if (flag == FMT_HDR10) nivel = 2;
  else if (flag >= 0) nivel = 1;
  if (s->dolbyVision) {
    int toca = ajustes_dolby_vision() && telaDv != 0;
#ifndef NV_ANDROID
#ifdef NV_TPK
    toca = toca && stream_e_mp4(s);
#else
    // LG: DV em MKV so com o ajuste "Dolby Vision em MKV" ligado.
    toca = toca && (stream_e_mp4(s) || ajustes_dv_mkv());
#endif
#endif
    // Profile 5 has no HDR10 base; prefer HDR10 in the same band. Keeping it
    // below HDR10 also prevents the MP4-first rule from promoting it.
    if (perfil5(s)) { if (nivel < 1) nivel = 1; }
    else if (toca) nivel = 4;
    // Tela SEM Dolby Vision (telaDv == 0 explicito, ex. Samsung): so o perfil 8
    // com base HDR10 toca como HDR10. DV sem perfil nem base declarada pode ser
    // perfil 5 e nao ha como saber: fica no nivel 1, abaixo do HDR10.
    else if (telaDv == 0 && !perfil8(s)) { if (nivel < 1) nivel = 1; }
    else if (nivel < 2) nivel = 2;        // perfil 8: a base HDR10 toca
  }
  return nivel;
}
static int degrauRes(const Stream *s) {
  return s->altura >= 2160 ? 3 : s->altura >= 1080 ? 2 : s->altura >= 720 ? 1 : 0;
}

// EVIDENCIA DE QUALIDADE ALEM DA RESOLUCAO (fontenota.h): tipo de lancamento,
// bitrate confiavel, audio, codec, idioma preferido e compatibilidade. Antes
// disto dois 1080p SDR empatavam e o +300 do MP4 decidia (Code Geass S1E3: um
// WEB-DL de 2 Mbps em MP4 na frente de um REMUX de 36 Mbps).
//
// CACHE POR INDICE DA LISTA: pontos() roda por fonte a cada quadro com a folha
// aberta, e a nota varre o texto inteiro da fonte. O texto nao muda depois de
// a fonte entrar; mudam a lista (geracao), a duracao conhecida e a preferencia
// de idioma — qualquer uma delas zera o cache.
static pthread_mutex_t notaTrava = PTHREAD_MUTEX_INITIALIZER;
static FonteNota *notaCache;
static int notaCacheN, notaCacheCap;
static unsigned notaCacheGer;
static double notaCacheDur;
static char notaCacheIdioma[16];
static double duracaoDaLista(void) {
  double seg = 0;
  pthread_mutex_lock(&fitMetaTrava);
  if (alvoLista[0])
    for (int i = 0; i < FIT_DUR_SLOTS; i++)
      if (!strcmp(fitDur[i].alvo, alvoLista)) {
        seg = fitDur[i].midiaSeg ? fitDur[i].midiaSeg : fitDur[i].metaSeg;
        break;
      }
  pthread_mutex_unlock(&fitMetaTrava);
  return seg;
}
static const char *idiomaPreferidoFonte(void) {
  const char *c = ajustes_fonte_idioma_audio() ? ling_audio() : "";
  return c ? c : "";
}
static int faixaIdiomaInformado(const char *raw, size_t n);
static const char *faixaIdiomaDoNome(const char *raw);
static size_t faixaIdiomaEtiqueta(const char *raw, char *codigo, size_t tam);
// O audio que o addon DECLAROU (audioIdiomas) contra a preferencia: 1 se ha
// lista, com *nivel = FN_IDIOMA_EXPLICITO quando a preferencia esta nela.
static int idiomaDeclaradoNota(const Stream *s, const char *pref, int *nivel) {
  const char *p = s->audioIdiomas;
  const char *fim = p + strnlen(p, sizeof s->audioIdiomas);
  int lista = 0;
  *nivel = FN_IDIOMA_NADA;
  while (p < fim) {
    const char *f = memchr(p, ',', (size_t)(fim - p)), *ate = f ? f : fim;
    char raw[sizeof s->audioIdiomas + 1], codigo[32];
    const char *cod;
    size_t len;
    while (p < ate && isspace((unsigned char)*p)) p++;
    while (ate > p && isspace((unsigned char)ate[-1])) ate--;
    len = (size_t)(ate - p);
    memcpy(raw, p, len); raw[len] = 0;
    if (faixaIdiomaInformado(raw, len)) {
      lista = 1;
      cod = faixaIdiomaDoNome(raw);
      if (!cod && faixaIdiomaEtiqueta(raw, codigo, sizeof codigo)) cod = codigo;
      if (cod && ling_casa(cod, pref)) *nivel = FN_IDIOMA_EXPLICITO;
    }
    p = f ? f + 1 : fim;
  }
  return lista;
}
static void notaAvaliar(const Stream *s, double dur, const char *idioma, FonteNota *nt) {
  FonteNotaEntrada e;
  memset(&e, 0, sizeof e);
  e.rotulo = s->rotulo; e.descricao = s->descricao; e.arquivo = s->arquivo;
  e.altura = s->altura; e.bytes = s->tamanhoBytes; e.tamanhoMB = s->tamanhoMB;
  e.duracaoSeg = dur; e.idiomaPref = idioma;
  if (idioma[0]) e.temIdiomaDeclarado = idiomaDeclaradoNota(s, idioma, &e.idiomaDeclarado);
  // Dicas dos selos: cobrem o `title` do addon, que o parser so guarda quando
  // falta a descricao (fontenota.h).
  { uint64_t b = s->badges;
    e.tierDica = b & badges_bit("q-remux") ? FN_TIER_REMUX : b & badges_bit("q-bluray") ? FN_TIER_BLURAY
               : b & badges_bit("q-webdl") ? FN_TIER_WEBDL : b & badges_bit("q-webrip") ? FN_TIER_WEBRIP : 0;
    e.audioDica = b & (badges_bit("a-truehd") | badges_bit("a-truehd-dv") | badges_bit("a-dtshdma") |
                       badges_bit("a-dtsx")) ? FN_AUD_SEM_PERDA
                : b & (badges_bit("a-atmos") | badges_bit("a-atmos-dv") | badges_bit("a-ddp") | badges_bit("a-dd") |
                       badges_bit("a-dd-dv") | badges_bit("a-dts") | badges_bit("a-dtshd")) ? FN_AUD_SURROUND : 0;
    e.codecDica = b & badges_bit("co-x265") ? FN_CODEC_HEVC : b & badges_bit("co-av1") ? FN_CODEC_AV1
                : b & badges_bit("co-x264") ? FN_CODEC_AVC : 0; }
#ifdef NV_LINUX_DESKTOP
  e.semHi10p = 0;   // o desktop decodifica em software
#else
  e.semHi10p = 1;   // TV/Android: Hi10P nao tem decodificador de hardware
#endif
  fontenota_avaliar(&e, nt);
}
static void notaDe(const Stream *s, FonteNota *nt) {
  double dur = duracaoDaLista();
  const char *idioma = idiomaPreferidoFonte();
  int i = lista && s >= lista && s < lista + n ? (int)(s - lista) : -1;
  if (i < 0) { notaAvaliar(s, dur, idioma, nt); return; }
  pthread_mutex_lock(&notaTrava);
  if (notaCacheGer != listaGeracao || notaCacheDur != dur || strcmp(notaCacheIdioma, idioma)) {
    notaCacheN = 0; notaCacheGer = listaGeracao; notaCacheDur = dur;
    snprintf(notaCacheIdioma, sizeof notaCacheIdioma, "%s", idioma);
  }
  if (i >= notaCacheN) {
    if (n > notaCacheCap) {
      FonteNota *nv = realloc(notaCache, sizeof *nv * (size_t)n);
      if (!nv) { pthread_mutex_unlock(&notaTrava); notaAvaliar(s, dur, idioma, nt); return; }
      notaCache = nv; notaCacheCap = n;
    }
    while (notaCacheN <= i) { notaAvaliar(&lista[notaCacheN], dur, idioma, &notaCache[notaCacheN]); notaCacheN++; }
  }
  *nt = notaCache[i];
  pthread_mutex_unlock(&notaTrava);
}
int stream_kbps(const Stream *s) {
  FonteNota nt;
  if (!s) return 0;
  notaDe(s, &nt);
  return nt.kbps;
}
int stream_kbps_atual(void) { return stream_kbps(stream_item(stream_atual())); }
// Evidencia + idioma de uma fonte, para comparar duas da mesma resolucao
// (memoria do automatico, stream_grupo_sem_perda).
// Evidence gap allowed before automatic memory yields to the current winner.
#define STREAM_MEMORIA_MARGEM 300
static long notaComparavel(const Stream *s) {
  FonteNota nt;
  notaDe(s, &nt);
  return fontenota_evidencia(&nt) + nt.ptsIdioma;
}

// QUALIDADE do modo Equilibrio e Qualidade maxima, sempre < 50000 (as multas de
// origem/cache/teto abaixo sao >= 140000, entao nenhum HDR compensa um plugin
// ou uma fonte fora de cache).
static long qualidade(const Stream *s, int modo) {
  int h = nivelHdr(s), pref = ajustes_fonte_hdr(), d = degrauRes(s);
  long q;
  if (pref == 1) h = 0;                                   // Indiferente
  if (pref == 2) { q = d * 10000L - (h ? 3000 : 0); h = 0; }   // Evitar: SDR no mesmo degrau
  else if (modo == 0) q = (d + (h > 0)) * 10000L + h * 1200L;  // Equilibrio: HDR vale um degrau
  else q = d * 10000L + h * 1500L;                             // Maxima: resolucao, depois formato
  q += s->altura / 10;
  if (s->mp4) q += 300;
  if (s->dolbyAtmos && ajustes_dolby_atmos()) q += 200;
  // Tipo de lancamento, bitrate, audio, codec e idioma, DENTRO do degrau: um
  // REMUX 1080p passa do WEB-DL 1080p, nunca de um 4K (fontenota_somar).
  { FonteNota nt; notaDe(s, &nt); q = fontenota_somar(q, &nt, 1); }
  return q;
}

#ifdef NV_TPK
// SAMSUNG NAO TOCA DTS NEM TRUEHD (#313; specs oficiais 2018+). Fonte cujo
// unico audio anunciado e DTS/DTS-HD/TrueHD abre mudo no .tpk. O selo vem do
// nome do arquivo: Atmos fica de fora (pode ser DD+ ou TrueHD) e qualquer selo
// Dolby Digital junto do DTS (nome com os dois) tira a multa. Pesa mais que um
// degrau de resolucao (10000) para o 1080p com AC3 passar na frente do 4K mudo,
// e continua longe das multas de cache/origem (>= 140000): so desempata a fila.
static long penalAudioTv(const Stream *s) {
  uint64_t recusa = badges_bit("a-dts") | badges_bit("a-dtshd") | badges_bit("a-dtshdma") |
                              badges_bit("a-dtsx") | badges_bit("a-truehd") | badges_bit("a-truehd-dv");
  uint64_t toca = badges_bit("a-dd") | badges_bit("a-ddp") | badges_bit("a-dd-dv") |
                            badges_bit("a-atmos") | badges_bit("a-atmos-dv");
  return (s->badges & recusa) && !(s->badges & toca) ? 20000 : 0;
}
#endif

// AS MULTAS de pontos() (teto, cache, origem, P2P, StreamFit, sem resolucao),
// em separado: o "MP4 primeiro" da LG (mp4PrimeiroNaFaixa) so reordena fontes
// com as MESMAS multas — e desempate, nunca passa por cima delas.
static long multasDeAlvo(const Stream *s, const char *alvo) {
  long m = 0;
#ifdef NV_TPK
  m += penalAudioTv(s);
#endif
  // ACIMA DO TETO vai para o fim da fila, e nao para fora dela: o teto e
  // preferencia, nao filtro. Uma lista em que so ha 4K e com teto de 1080p tem
  // de continuar tocando — em 4K, com uma linha no log dizendo por que.
  // SEM RESOLUCAO (0p) vem depois de toda fonte com resolucao no mesmo estado de
  // cache: a altura desconhecida nao e prova de nada (#284). Maior que a
  // qualidade (< 50000), menor que cache/origem/teto.
  if (s->altura <= 0) m += 60000;
  if (!cabeNoTeto(s)) m += 1000000;
  // Fora de cache conhecido tambem sai do automatico (foraDoAuto, #402).
  // O peso continua util para quem inspeciona a pontuacao de uma fonte.
  if (s->foraCache) m += 500000;
  // P2P do servidor de streaming: o fim da fila. O automatico nem chega a
  // toca-lo (nao ha debrid que o resolva), mas a ORDEM da folha tambem conta:
  // link direto primeiro, torrent sem garantia de peers por ultimo.
  if (soP2P(s)) m += 600000;
  // ORIGEM, depois de qualidade/HDR/cache (R9): o plugin so ganha de uma fonte
  // de addon que esta FORA do cache (-500000, que so abre um aviso de 8 s) ou
  // que estoura o teto; de qualquer fonte de addon em cache, de qualquer
  // altura, ele perde. Sem outra opcao ele toca como sempre.
  if (ehPlugin(s)) m += 200000;
  // MEDIDA PESADA PARA A CONEXAO: abaixo de toda fonte normal (4K DV MP4
  // inteiro soma 137 mil), acima do plugin. So com medida confiavel.
  else if (ajustes_fonte_prioridade() != 1 && fitPesadaAutoAlvo(s, alvo)) m += 140000;
  return m;
}

static long pontosDoAlvo(const Stream *s, const char *alvo) {
  long p = 0;
  // DOLBY VISION SO VALE PONTO EM MP4 — e isto e medida, nao teoria.
  //
  // Marcado no aparelho do dono (LG C9, webOS 4.10) tocando um MKV que o addon
  // anunciava como DV:
  //   hdr do pipeline: HDR10 (fonte DV=1)
  // A TV REBAIXOU para HDR10. E o comportamento ja relatado para Matroska —
  // webOS aciona DV nativo em MP4 e cai para HDR10 em MKV — agora confirmado
  // aqui em vez de citado.
  //
  // O que isso significa na pratica: num perfil 5 a camada base NAO e
  // compativel com HDR10 (e IPT-PQ), entao decodifica-la como HDR10 produz
  // exatamente as cores lavadas que o dono relatou. Preferir a versao DV em
  // MKV era escolher, de proposito, o arquivo que fica PIOR nesta TV.
  //
  // Nao ha como consertar a decodificacao pelo caminho da URI: o Kodi so
  // resolve descartando a camada de realce e reescrevendo o RPU, o que exige
  // demuxar e alimentar o pipeline por buffer — outro projeto, ja registrado em
  // video.c. O que ESTA ao alcance e parar de premiar a fonte que nao serve.
  { int modo = ajustes_fonte_prioridade();
    if (modo == 2) {
      // COMECAR RAPIDO: o que abre depressa na conexao desta TV. Resolucao
      // conta por degrau (nao pula 4K na frente de tudo), e cada GB do arquivo
      // custa 4000, ate 40000: um 1080p de 4 GB passa na frente de um 4K de
      // 60 GB. Cache e origem seguem decidindo antes (multas abaixo) e o
      // StreamFit rebaixa a fonte que a medida confiavel diz que nao cabe. O
      // formato so desempata (Preferir +, Evitar -).
      long gb = (long)(s->tamanhoBytes >> 30);
      p += degrauRes(s) * 10000L + s->altura / 10;
      if (s->mp4) p += 300;
      p -= gb > 10 ? 40000 : gb * 4000;
      { int pref = ajustes_fonte_hdr(), h = nivelHdr(s);
        if (pref == 0) p += h * 50; else if (pref == 2 && h) p -= 50; }
      // Sem a evidencia de qualidade (o modo e abrir rapido), mas com o idioma
      // preferido e a compatibilidade (Hi10P, 4K upscale).
      { FonteNota nt; notaDe(s, &nt); p = fontenota_somar(p, &nt, 0); }
    } else p += qualidade(s, modo);
  }
#ifdef NV_VIDAA
  { unsigned k;
    for (k = 0; k < N_REGRAS_VIDAA; k++)
      if (REGRAS_VIDAA[k].bate(s)) p += REGRAS_VIDAA[k].pontos;
  }
#endif
  p -= multasDeAlvo(s, alvo);
  return p;
}
static long pontos(const Stream *s) { return pontosDoAlvo(s, NULL); }

long stream_pontos(const Stream *s) { return s ? pontos(s) : 0; }

// LG, AUTO-PLAY: MP4 PRIMEIRO NA MESMA FAIXA DE RESOLUCAO (pedido do dono,
// 2.0.3, C9). Com auto-play ligado, HDR em "Preferir" e Dolby Vision ligado, o
// MP4 vem antes de MKV e outros DA MESMA faixa (degrauRes) — ate de DV em MKV:
// MP4 DV > MP4 HDR > MP4 SDR > o resto pela regra de sempre. Na LG o MP4 abre
// direto no player da TV, com o DV dela; o MKV DV depende do nosso demux.
//   * nunca desce de resolucao: so reordena dentro da faixa, e o MP4 sobe so
//     ate logo acima da melhor nao-MP4 da faixa (um 4K MKV que ganhava de toda
//     a faixa 1080p continua ganhando de um 1080p MP4);
//   * as regras de auto-play (grupo do fonteregra) e as multas (cache, origem,
//     teto, StreamFit) ficam acima: so fontes do mesmo grupo e com as mesmas
//     multas entram na comparacao;
//   * Samsung (.tpk/.wgt), Android e o desktop Linux: nada muda.
static int lgMp4Primeiro(void) {
#if NV_STREAMS_LG
  return !ajustes_fonte_manual() && ajustes_fonte_hdr() == 0 && ajustes_dolby_vision();
#else
  return 0;
#endif
}
// 0 = nao e MP4; 1 MP4 SDR, 2 MP4 HDR, 3 MP4 com DV que esta TV toca.
static int classeMp4(const Stream *s) {
  int h;
  if (!stream_e_mp4(s)) return 0;
  h = nivelHdr(s);
  return h == 4 ? 3 : h > 0 ? 2 : 1;
}
// `pts` (na ordem de `idx`, ou de ORD(q) com idx NULL) e ajustado no lugar:
// em cada (grupo, faixa, multas) com alguma nao-MP4 elegivel, os MP4 sobem
// para logo acima da melhor delas, em ordem de classe e depois de pontos. So
// sobe, nunca desce. `grp` e `excl` podem ser NULL. Devolve quantos subiram.
static int mp4PrimeiroNasFontes(const Stream *fontes, const char *alvo, const int *idx, long *pts, const signed char *grp,
                              const unsigned char *excl, int total) {
  int q, r, subiram = 0;
  long *orig;
  if (total < 2) return 0;
  // A comparacao e sobre os pontos de ANTES: o MP4 que ja subiu nao muda o
  // degrau dos outros.
  orig = malloc(sizeof *orig * (size_t)total);
  if (!orig) return 0;
  memcpy(orig, pts, sizeof *orig * (size_t)total);
  for (q = 0; q < total; q++) {
    const Stream *s = &fontes[idx ? idx[q] : ORD(q)];
    int g = grp ? grp[q] : 0, d = degrauRes(s), c = classeMp4(s), acima = 0;
    long mq = multasDeAlvo(s, alvo), teto = 0, novo;
    int temNao = 0, hdrNaoMp4 = 0;
    if (!c || (excl && excl[q]) || g < 0) continue;
    for (r = 0; r < total; r++) {
      const Stream *o = &fontes[idx ? idx[r] : ORD(r)];
      int co;
      if (r == q || (excl && excl[r]) || (grp ? grp[r] : 0) != g || degrauRes(o) != d ||
          multasDeAlvo(o, alvo) != mq) continue;
      co = classeMp4(o);
      if (!co) {
        if (!temNao || orig[r] > teto) teto = orig[r];
        temNao = 1;
        if (nivelHdr(o) >= 2) hdrNaoMp4 = 1;
        continue;
      }
      // Outro MP4 da mesma faixa: quantos ficam ABAIXO deste (classe, pontos,
      // e a ordem da lista no empate) decide o degrau dele acima da nao-MP4.
      if (co < c || (co == c && (orig[r] < orig[q] || (orig[r] == orig[q] && r > q)))) acima++;
    }
    if (!temNao) continue;
    // Profile 5 has no HDR10 base; automatic promotion cannot put it ahead of
    // an HDR10 non-MP4 in the same band (IPT-PQ washes out).
    if (perfil5(s) && hdrNaoMp4) {
      if (teto < orig[q]) { pts[q] = teto; subiram++; }
      continue;
    }
    novo = teto + 1 + acima;
    if (novo > orig[q]) { pts[q] = novo; subiram++; }
  }
  free(orig);
  return subiram;
}
static int mp4PrimeiroNaFaixa(const int *idx, long *pts, const signed char *grp,
                              const unsigned char *excl, int total) {
  return mp4PrimeiroNasFontes(lista, NULL, idx, pts, grp, excl, total);
}
static const char *nomeFaixa(const Stream *s) {
  static const char *const N[] = { "SD", "720p", "1080p", "2160p" };
  return N[degrauRes(s)];
}

// QUAIS FONTES O AUTOMATICO PODE TOCAR, E EM QUE ORDEM DE GRUPO (#202). A
// regra e de fonteregra.h; aqui so o texto que a regex le (o mesmo do
// oficial: addon, nome, titulo/descricao e url) e um cache por indice, porque
// autoParcialPronto pergunta a cada quadro e a regex custa. O cache cai com a
// lista nova (geracao), com a regra mudada (versao) ou com Ajustes mudados.
static FonteRegraCfg regraCfg(void) {
  FonteRegraCfg c;
  c.escopo = ajustes_fonte_escopo();
  c.regexModo = ajustes_fonte_regex_modo();
  c.usarOutros = ajustes_fonte_usar_outros();
  return c;
}
static pthread_mutex_t grupoTrava = PTHREAD_MUTEX_INITIALIZER;
static signed char *grupoCache;
static int grupoCacheN, grupoCacheCap;
static unsigned grupoCacheGer, grupoCacheVer;
static FonteRegraCfg grupoCacheCfg;
static int grupoDaFonte(const FonteRegraCfg *c, const Stream *s) {
  char t[sizeof s->provedor + sizeof s->rotulo + sizeof s->descricao + sizeof s->arquivo + 1200];
  // O hash so entra quando existe, como no oficial (streamSearchableText): com
  // " %s" vazio o texto terminava em espaco e "\.mkv$" nunca casava.
  snprintf(t, sizeof t, "%s %s %s %s %.1024s%s%s", s->provedor, s->rotulo, s->descricao,
           s->arquivo, s->url, s->infoHash[0] ? " " : "", s->infoHash);
  return fonteregra_grupo(c, s->provedor, ehPlugin(s), t);
}
// Chamar com a lista estavel (verTrava, ou o fio da tela que e quem a troca).
static int grupoDe(int i) {
  if (i >= 0 && i < n && lista[i].filtro.naoVod) return 0;
  FonteRegraCfg c = regraCfg();
  unsigned v = fonteregra_versao();
  int g;
  if (i < 0 || i >= n) return -1;
  pthread_mutex_lock(&grupoTrava);
  if (grupoCacheGer != listaGeracao || grupoCacheVer != v ||
      memcmp(&grupoCacheCfg, &c, sizeof c)) {
    grupoCacheN = 0; grupoCacheGer = listaGeracao; grupoCacheVer = v; grupoCacheCfg = c;
  }
  if (i >= grupoCacheN) {
    if (n > grupoCacheCap) {
      signed char *nv = realloc(grupoCache, (size_t)n);
      if (!nv) { pthread_mutex_unlock(&grupoTrava); return grupoDaFonte(&c, &lista[i]); }
      grupoCache = nv; grupoCacheCap = n;
    }
    while (grupoCacheN < n) { grupoCache[grupoCacheN] = (signed char)grupoDaFonte(&c, &lista[grupoCacheN]); grupoCacheN++; }
  }
  g = grupoCache[i];
  pthread_mutex_unlock(&grupoTrava);
  return g;
}
int stream_grupo_regra(int i) { return grupoDe(i); }
// A ultima escolha nao achou candidata SO por causa das regras (#202): ha
// fonte nao excluida, mas nenhuma e permitida. app.c abre a folha de fontes,
// como o oficial faz quando o auto-play nao acha nada.
static volatile int regraBloqueou;
int stream_regra_bloqueou(void) { return regraBloqueou; }
static int pendenteGrupoCb(const char *nome, int plugin, void *u) {
  return fonteregra_grupo_pendente((const FonteRegraCfg *)u, nome, plugin);
}
// A posicao, na ordem dos add-ons, do melhor add-on que ainda nao respondeu
// (FR_ORDEM_SEM = fora da ordem; quem nunca toca por regra nao conta).
static int pendenteRankCb(const char *nome, int plugin, void *u) {
  if (fonteregra_grupo_pendente((const FonteRegraCfg *)u, nome, plugin) < 0) return -1;
  return fonteregra_ordem_rank(nome);
}
int  stream_cabe_no_teto(const Stream *s) { return s ? cabeNoTeto(s) : 1; }
// O add-on `nome` pode dar fonte ao automatico ("Fontes do auto-play")? Para
// app.c so esperar pela fonte lembrada quando ela poderia ser escolhida.
int  stream_addon_no_escopo(const char *nome) {
  FonteRegraCfg rc = regraCfg();
  if (!nome || !nome[0]) return 0;
  return fonteregra_grupo_pendente(&rc, nome, 0) >= 0 || fonteregra_grupo_pendente(&rc, nome, 1) >= 0;
}

// Endereco de aviso e nao de conteudo. Estes dois foram MEDIDOS no aparelho:
// o AIOStreams manda para slate.m3u8/slate.mp4 ("This playback link couldn't be
// verified") quando o link expirou, e o Debridio para downloading.mp4 quando o
// arquivo ainda nao esta em cache no Real-Debrid. Os dois sao MP4 validos de
// ~120s que TOCAM NORMALMENTE — nao ha erro para detectar, so o endereco.
static int enderecoDeAviso(const char *u) {
  u = nv_media_url(u);
  return strstr(u, "downloading.mp4") || strstr(u, "/slate") ||
         strstr(u, "slate.mp4") || strstr(u, "slate.m3u8") ? 1 : 0;
}

int stream_fonte_disponivel(const Stream *s) {
  return s && (s->url[0] || s->infoHash[0]) && fonteOferecida(s) && !ehInformativa(s) && !s->foraCache &&
    !enderecoDeAviso(s->url);
}
int stream_filme_consultar(const AddonsConsulta *consulta, const char *id,
                           int (*cancelado)(void *), void *ctx) {
  return addons_consulta_filme(consulta, id, cancelado, ctx);
}
int stream_filme_fontes(const char *id) {
  if (!id || !*id || strcmp(id, alvoLista) || addons_ocupado()) return -1;
  // The detail action layout asks this repeatedly on every update/draw.
  // Never walk the entire stream list or run informational-name checks again
  // until a source or availability setting changes.
  static unsigned lastGen, lastRev;
  static int lastN=-1, lastDebrid=-1, lastP2p=-1, count;
  unsigned rev=atomic_load(&folhaRevisao);
  int debrid=debrid_ativo(), p2p=p2p_ativo();
  if (lastGen==listaGeracao && lastRev==rev && lastN==n &&
      lastDebrid==debrid && lastP2p==p2p) return count;
  int qtd = 0;
  pthread_mutex_lock(&verTrava);
  rev=atomic_load(&folhaRevisao);
  for (int i = 0; i < n; i++) if (stream_fonte_disponivel(&lista[i])) qtd++;
  lastGen=listaGeracao; lastRev=rev; lastN=n;
  lastDebrid=debrid; lastP2p=p2p; count=qtd;
  pthread_mutex_unlock(&verTrava);
  return qtd;
}

// PLAYLIST HLS SEM UM SEGMENTO SEQUER e fonte MORTA, e ela passava na
// verificacao.
//
// MEDIDO na LG, canal da FrostView que o dono relatou como "nao toca mais": o
// proxy devolve HTTP 200, `application/vnd.apple.mpegurl`, 98 bytes:
//     #EXTM3U
//     #EXT-X-VERSION:3
//     #EXT-X-TARGETDURATION:2
//     #EXT-X-MEDIA-SEQUENCE:0
//     #EXT-X-PLAYLIST-TYPE:LIVE
// Cabecalho e mais nada — nenhum #EXTINF, nenhum .ts, nenhuma variante. A
// origem (praia13.com) responde 522, ou seja o canal caiu e o proxy passou a
// servir um esqueleto. rede_url_final so pergunta "a URL resolve?", e resolve:
// a fonte era marcada OK, ia para o pipeline, e o webOS respondia
// `errorCode 100 "Playing error"` — que e o sintoma sem nenhuma pista.
// Outro canal do mesmo addon devolve 1585 bytes e toca, entao isto separa
// fonte morta de fonte viva no mesmo servidor.
//
// So para .m3u8: o custo e um GET de poucos KB na fonte que ja ia ser usada, e
// so acontece na candidata que chegou ate aqui. MP4 continua julgado pelo
// endereco, como antes.
static int playlistVazia(const char *url, const char *cabecalhos) {
  char *corpo;
  const char *vetor[8];
  char copia[512];
  long n = 0;
  int vazia, status = 0, nc = 0;
  url = nv_media_url(url);
  if (!strstr(url, ".m3u8") && !strstr(url, "m3u8")) return 0;
  // Os cabecalhos que o addon exigiu (behaviorHints.proxyHeaders). Sem eles um
  // CDN que confere Referer devolve 403 — medido: 403 sem, 200 com.
  if (cabecalhos && *cabecalhos) {
    char *l, *ctx = NULL;
    snprintf(copia, sizeof copia, "%s", cabecalhos);
    for (l = strtok_r(copia, "\n", &ctx); l && nc < 7; l = strtok_r(NULL, "\n", &ctx))
      vetor[nc++] = l;
  }
  vetor[nc] = NULL;
  corpo = rede_baixar_st(url, 8, nc ? vetor : NULL, &status);
  if (corpo) n = (long)strlen(corpo);
  if (!corpo) return 0;    // nao baixou: nao e prova de vazia, deixa passar
  // STATUS FORA DE 2xx NAO E PLAYLIST VAZIA — E RECUSA, E O CORPO E A PAGINA DE
  // ERRO.
  //
  // Este ramo e o defeito do relato de 17/09 no alvo Samsung. La a requisicao
  // sai por XHR, e o navegador PROIBE definir Referer, Origin e User-Agent:
  // os cabecalhos acima sao ignorados em silencio e o CDN responde 403. O corpo
  // do 403 (4,5 KB de HTML) voltava como se fosse a playlist, nao tinha
  // #EXTINF, e o canal era marcado "fora do ar" ANTES de o AVPlay tentar —
  // que e quem realmente sabe mandar cabecalho na TV. A tela dizia "nao foi
  // possivel abrir a fonte" sem nunca ter tentado abrir.
  //
  // Deixar passar e o certo: esta funcao existe para descartar canal
  // comprovadamente morto, e 403 nao prova isso.
  if (status && (status < 200 || status >= 300)) {
    printf("[fonte] playlist respondeu HTTP %d, nao julgo (pode ser cabecalho que o player manda)\n",
           status);
    free(corpo);
    return 0;
  }
  // Um segmento (#EXTINF) ou uma variante (#EXT-X-STREAM-INF) bastam. A lista
  // mestre so tem variantes; a de midia so tem segmentos.
  vazia = !strstr(corpo, "#EXTINF") && !strstr(corpo, "#EXT-X-STREAM-INF");
  if (vazia)
    printf("[fonte] playlist sem segmento (%ld B)\n", n);
  free(corpo);
  return vazia;
}

// VERIFICACAO DAS CANDIDATAS: EM SERIE, E SO ATE A PRIMEIRA QUE SERVE — #130.
//
// HISTORICO, para ninguem desfazer por velocidade. Ate a 1.4.3 isto era um
// lote de 4 fios sobre ate 8 candidatas (+ a preferida). A regra de escolha era
// a mesma ("a de maior pontuacao que resolve"), so que os 4 fios saiam JUNTOS
// e cada um, ao terminar, pegava a proxima da fila enquanto a primeira ainda
// nao tinha resposta. Com a primeira sendo um torrent lento no TorBox (cache,
// createtorrent, ate 3 olhadas no mylist, requestdl), os outros tres fios
// passavam por 4, 5, 6... Resultado no painel do relator do #130: SEIS
// arquivos da Lioness carregados para UMA reproducao — e cada um conta na cota
// do mes do servico.
//
// Conferir uma candidata de debrid nao e so perguntar. O GET com Range que
// rede_url_final faz no link de reproducao do AIOStreams e o que manda o
// AIOStreams adicionar o torrent na conta; o infoHash sem url passa por
// debrid_resolver, que faz createtorrent/addMagnet. Nos dois casos a conta da
// pessoa ganha um arquivo.
//
// O QUE A SERIE CUSTA EM TEMPO: nada, quando a primeira serve — o lote tambem
// esperava o veredito da PRIMEIRA DA ORDEM antes de decidir (issue #61). So
// quando ha falhas na frente elas passam a somar em vez de se sobrepor, e a
// falha tipica (fora de cache, aviso, 4xx) responde em segundos.
//
// A fila e montada por fonteauto.c: no modo "Primeira da lista" ela tem UMA
// candidata, e nenhuma outra URL e tocada.
#define VER_MAX  16

// A lista pode ser trocada por stream_definir_lista enquanto uma candidata e
// conferida fora da trava. A geracao diz se o indice ainda e da mesma lista;
// sem ela, a url resolvida de um episodio ia parar na linha de mesmo numero
// do episodio seguinte.
typedef struct {
  unsigned geracao; _Atomic int abortou; unsigned rodada; int antecipada; uint64_t sessao;
  FonteFiltroConfig filtro;
} Conferencia;
// A CONFERENCIA DA CORRIDA PARALELA mora no heap, com contagem: os fios de
// fonteparalela que ainda conferem quando ela volta continuam lendo e
// escrevendo nela (c->abortou, c->rodada). Na pilha de stream_primeira_boa, o
// quadro ja estava desfeito — o ASAN pegou SEGV em verificarOuParar no Mac.
// Duas referencias: a de quem pediu e a da corrida (solta pelo ultimo fio).
typedef struct { Conferencia c; _Atomic int refs; } ConfDona;
static void soltarConf(void *u) {
  ConfDona *d = u;   // `c` e o primeiro campo: o ponteiro e o mesmo
  if (atomic_fetch_sub(&d->refs, 1) == 1) free(d);
}

#ifdef NV_VIDAA
__attribute__((unused))
#endif
static int resolverUrl(const char *url, const char *cabecalhos, int segundos,
                        char *fim, unsigned tam, char *mime, unsigned mimeTam, long *corpo) {
  const char *vetor[8];
  char copia[512];
  int nc = 0, http = 0;
#ifdef __EMSCRIPTEN__
  int restrito = 0;
#endif
  if (cabecalhos && *cabecalhos) {
    char *l, *ctx = NULL;
    snprintf(copia, sizeof copia, "%s", cabecalhos);
    for (l = strtok_r(copia, "\n", &ctx); l && nc < 7; l = strtok_r(NULL, "\n", &ctx)) {
      vetor[nc++] = l;
#ifdef __EMSCRIPTEN__
      if (!strncasecmp(l, "Referer:", 8) || !strncasecmp(l, "Origin:", 7) ||
          !strncasecmp(l, "User-Agent:", 11)) restrito = 1;
#endif
    }
  }
  vetor[nc] = NULL;
  // O tipo e o tamanho do corpo vem da MESMA sonda: nenhum pedido a mais.
  if (rede_url_final_tipo(url, segundos, nc ? vetor : NULL, fim, tam, &http,
                          mime, mimeTam, corpo)) return 1;
#ifdef __EMSCRIPTEN__
  // XHR nao manda estes cabecalhos; AVPlay manda. A recusa nao prova que a
  // fonte morreu (mesmo contrato de playlistVazia). 5xx nao entram aqui.
  if ((http == 401 || http == 403) && restrito && strlen(url) < tam) {
    memcpy(fim, url, strlen(url) + 1);
    printf("[fonte] sonda HTTP %d com cabecalho controlado pelo navegador: quem decide e o player\n", http);
    return 1;
  }
#endif
  return 0;
}

void (*stream_cdn_lembrar)(const char *orig, const char *final, const char *cabecalhos, uint64_t sessao);

static int verificarUma(int i, Conferencia *c) {
  char fim[NV_MEDIA_URL_MAX], url[NV_MEDIA_URL_MAX], cab[512], mime[96], addon[sizeof lista->provedor];
  int fileIdx, ok = 0;
  long corpo = -1;
  char infoHash[48];
  mime[0] = 0;
  pthread_mutex_lock(&verTrava);
  // Copia do que precisa, sob a trava: fora dela `lista[]` pode ser trocada.
  // Lista trocada por baixo: a candidata nao existe mais, e nada adiante dela
  // vale ser conferido — parar aqui e o que nao toca uma URL a toa.
  if (!nv_perfil_sessao_atual(c->sessao) || listaGeracao != c->geracao || i >= n) {
    c->abortou = 1;
    pthread_mutex_unlock(&verTrava);
    return 0;
  }
  if (!fontefiltro_permite(&c->filtro, &lista[i].filtro) || (!lista[i].filtro.naoVod && lista[i].foraCache) || excedeDecoder(&lista[i]) || fontesmortas_idade(&lista[i]) >= 0) {
    pthread_mutex_unlock(&verTrava); return 0;
  }
  snprintf(url, sizeof url, "%s", lista[i].url);
  snprintf(cab, sizeof cab, "%s", lista[i].cabecalhos);
  snprintf(infoHash, sizeof infoHash, "%s", lista[i].infoHash);
  snprintf(addon, sizeof addon, "%s", lista[i].provedor);
  fileIdx = lista[i].fileIdx;
  pthread_mutex_unlock(&verTrava);

  // A limited account must never be probed beside its visible stream.
  // Playback performs the account check after closing the previous HTTP request.
  if (xtream_url_limitada(url)) return 1;
  if (!url[0] && infoHash[0]) {
    // Link recem-saido do unrestrict: nao precisa da segunda viagem abaixo.
    int fora = 0;
    if (debrid_resolver_cache(infoHash, fileIdx, url, sizeof url, &fora)) {
      pthread_mutex_lock(&verTrava);
      if (nv_perfil_sessao_atual(c->sessao) && listaGeracao == c->geracao && i < n) {
        snprintf(lista[i].url, sizeof lista[i].url, "%s", url);
        cacheConfirmar(&lista[i]); // o resolvedor cache-only ja confirmou, sem nova consulta
        ok = 1;
      } else c->abortou = 1;
      pthread_mutex_unlock(&verTrava);
    } else {
      pthread_mutex_lock(&verTrava);
      if (nv_perfil_sessao_atual(c->sessao) && listaGeracao == c->geracao && i < n && fora) {
        lista[i].foraCache = 1;
        atomic_fetch_add(&folhaRevisao, 1);
        lista[i].cacheNativo = 0;
        // #205: se for a carta em foco na folha, ela muda de lugar no proximo
        // montar(). Avisar o fio da UI, que prende o foco pelo indice (o
        // mesmo focoFixo de stream_lista_acrescentar).
        atomic_store(&foraCacheFoco, i);
      }
      pthread_mutex_unlock(&verTrava);
      printf("[fonte] %d torrent nao resolveu no debrid\n", i);
    }
  } else if (!url[0]) {
    ok = 0;
  } else {
    // -1 so sai na VIDAA: url de video nunca passa pelo /v1/proxy, entao um
    // bloqueio de conteudo misto ou de CORS e rotineiro ali, nao prova de fonte
    // morta. Mesma politica de playlistVazia: sem como conferir, presume viva.
    // Sem tipo/tamanho do corpo ali (mime vazio, corpo -1): naovideo_mime nao pega.
#ifdef NV_VIDAA
    int r = rede_url_final_vidaa(url, 10, fim, sizeof fim);
#else
    int r = resolverUrl(url, cab, 10, fim, sizeof fim, mime, sizeof mime, &corpo);
#endif
    if (r < 0) {
      printf("[fonte] %d sem confirmacao (bloqueio de rede na vidaa); presumindo viva\n", i);
      ok = 1;
    } else if (!r) {
      printf("[fonte] %d nao resolveu\n", i);
    } else if (naovideo_mime(mime, fim, corpo)) {
      // Linha de aviso do addon (doacao, Discord, "indisponivel"): a URL leva a
      // uma pagina, nao a um video. Fica marcada na folha e o automatico passa
      // para a proxima da ordem da pessoa sem abrir o player.
      printf("[fonte] nao e video: %s %s\n", addon[0] ? addon : "?",
             mime[0] ? mime : (corpo >= 0 ? "corpo-minusculo" : "sem-tipo"));
      fflush(stdout);
      pthread_mutex_lock(&verTrava);
      if (nv_perfil_sessao_atual(c->sessao) && listaGeracao == c->geracao && i < n) {
        lista[i].naoVideo = 1; atomic_fetch_add(&folhaRevisao, 1);
      }
      pthread_mutex_unlock(&verTrava);
    } else if (enderecoDeAviso(fim)) {
      printf("[fonte] %d e aviso (%.60s)\n", i, fim);
    } else if (!nv_perfil_sessao_atual(c->sessao)) { c->abortou = 1;
    } else if (playlistVazia(fim, cab)) {
      printf("[fonte] %d tem playlist vazia (canal fora do ar)\n", i);
    } else {
      ok = 1;
      if (stream_cdn_lembrar) stream_cdn_lembrar(url, fim, cab, c->sessao);
    }
  }
  return ok;
}

// A MESMA CONFERENCIA de verificarUma, para uma URL avulsa (fontevolta.c):
// segue os redirecionamentos com um GET de 64 bytes e recusa o endereco de
// aviso do debrid e a playlist sem segmento. 5 s e nao 10: quem chama ja esta
// tocando a URL em paralelo e so quer saber cedo se ela morreu.
int stream_url_serve(const char *url, const char *cabecalhos) {
  uint64_t sessao = nv_perfil_sessao_ler();
  char fim[NV_MEDIA_URL_MAX], mime[96];
  long corpo = -1;
  if (!url || !*url) return 0;
  if (!resolverUrl(url, cabecalhos, 5, fim, sizeof fim, mime, sizeof mime, &corpo)) return 0;
  if (naovideo_mime(mime, fim, corpo)) return 0;
  if (enderecoDeAviso(fim)) return 0;
  if (playlistVazia(fim, cabecalhos)) return 0;
  if (stream_cdn_lembrar) stream_cdn_lembrar(url, fim, cabecalhos, sessao);
  return 1;
}

// fonteauto_primeira nao sabe de lista trocada: depois de uma conferencia
// abortada, as candidatas seguintes "falham" sem tocar a rede.
static int verificarOuParar(int i, void *u) {
  Conferencia *c = u;
  int ok;
  if (c->abortou || !nv_perfil_sessao_atual(c->sessao)) { c->abortou = 1; return 0; }
  ok = verificarUma(i, c);
  // A antecipada pode ter falhado no decoder enquanto esta URL era conferida.
  pthread_mutex_lock(&verTrava);
  if (!nv_perfil_sessao_atual(c->sessao) || listaGeracao != c->geracao) c->abortou = 1;
  if (c->abortou || i >= n || excedeDecoder(&lista[i])) ok = 0;
  pthread_mutex_unlock(&verTrava);
  // A candidata que o player ja abriu (fonteantecipa.h): o veredito vai para o
  // fio principal, e um erro do player ANTES dele vale como "nao serviu".
  if (i == c->antecipada) {
    if (ok && fa_player_falhou_foi(c->rodada, i)) {
      ok = 0;
      printf("[fonte] %d ja tinha falhado no player; descartada\n", i);
    }
    if (nv_perfil_sessao_travar(c->sessao)) {
      fa_concluir(c->rodada, i, ok); nv_perfil_sessao_destravar();
    }
  }
  return ok;
}
// Candidata que nao serviu sai da fila DESTA lista: a proxima escolha (o
// reenvio de tentarProximaFonteVOD em app.c) nao a confere de novo — seria
// mais um arquivo no painel do debrid por uma fonte que ja se sabe ruim.
static void falhouUma(int i, void *u) {
  Conferencia *c = u;
  if (c->abortou || !nv_perfil_sessao_travar(c->sessao)) return;
  pthread_mutex_lock(&verTrava);
  if (listaGeracao == c->geracao) stream_automatico_excluir(i);
  pthread_mutex_unlock(&verTrava);
  nv_perfil_sessao_destravar();
}

// URLs (so o host importa) para aquecer.c abrir a conexao antes: as primeiras
// fontes da lista que o automatico tentaria. Torrent sem link entra pela API do
// debrid, que e o host que a resolucao vai pedir. Nunca resolve nada.
int stream_urls_para_aquecer(char dst[][256], int max) {
  const char *api[4];
  int k, q = 0, a, na = 0, vistas = 0;
  pthread_mutex_lock(&verTrava);
  for (k = 0; k < n && q < max && vistas < 3; k++) {
    int i = ORD(k);
    if (foraDoAuto(i)) continue;
    if (lista[i].url[0]) {
      snprintf(dst[q++], 256, "%s", lista[i].url);
      vistas++;
    } else if (lista[i].infoHash[0] && debrid_ativo()) {
      if (!na) na = debrid_origens(api, 4);
      for (a = 0; a < na && q < max; a++) snprintf(dst[q++], 256, "%s", api[a]);
      vistas++;
    }
  }
  pthread_mutex_unlock(&verTrava);
  return q;
}

// A candidata que o player pode abrir ja (fonteantecipa.h), so se ainda for da
// lista em memoria. -1 = nenhuma.
int stream_antecipada(int *estado) {
  unsigned ger;
  int e = FA_NADA, i = fa_ver(&e, &ger);
  pthread_mutex_lock(&verTrava);
  if (i < 0 || i >= n || ger != listaGeracao) { i = -1; e = FA_NADA; }
  pthread_mutex_unlock(&verTrava);
  if (estado) *estado = e;
  return i;
}

int stream_qtd_torrents(void) {
  int i, q = 0;
  pthread_mutex_lock(&verTrava);
  for (i = 0; i < n; i++) if (!lista[i].url[0] && lista[i].infoHash[0]) q++;
  pthread_mutex_unlock(&verTrava);
  return q;
}

// #486: Torrentio sem debrid e P2P desligado = torrents descartados calados; a
// folha so falava do debrid e o cartao do player era o generico. Com P2P neste
// pacote (motor ou servidor), quantos ele tocaria; 0 = nada a sugerir.
// O CONTADOR vem ANTES de qualquer pergunta: folha e cartao chamam a cada
// quadro e uma consulta sem torrent descartado nao pode tocar o resto — a
// disponibilidade do motor NAO e perguntada aqui (dlopen do .tpk no fio da
// tela): vem guardada do fio da consulta (stream_preparar_dica_p2p).
// .wgt: o P2P fica oculto nos Ajustes e ajustes_p2p_ligado() e sempre 0
// (a8e7685d) — "ligue o P2P" seria uma dica impossivel de seguir.
int stream_torrents_para_p2p(void) {
  int p2p = descartadosP2P;
  if (!debrid_ativo()) p2p += descartadosSemDebrid - descartadosP2P;
  if (p2p <= 0 || p2p_ativo()) return 0;
#ifdef __EMSCRIPTEN__
  return 0;
#else
  return (ajustes_p2p_url()[0] || atomic_load(&motorP2pParaDica)) ? p2p : 0;
#endif
}

// #599: explain partial results without changing the empty-sheet diagnosis.
static int dicaTorrents(char *texto, size_t tam) {
  int p2p = stream_torrents_para_p2p();
  int debrid = !debrid_ativo() ? descartadosSemDebrid - descartadosP2P : 0;
  int qtd = p2p > 0 ? p2p : debrid;
  // Keep the summary within the footer area reachable from the last source.
  char nomes[192] = "";
  if (!n || qtd <= 0) return 0;
  for (int i = 0; i < nDescartadosAddon; i++) {
    int total = debrid_ativo() ? descartadosAddon[i].p2p :
      descartadosAddon[i].total - (p2p > 0 ? 0 : descartadosAddon[i].p2p);
    size_t len = strlen(nomes);
    if (total > 0 && len + sizeof descartadosAddon[i].nome + 24 < sizeof nomes)
      snprintf(nomes + len, sizeof nomes - len, "%s%s: %d", len ? ", " : " (", descartadosAddon[i].nome, total);
    else if (total > 0) {
      strncat(nomes, ", …", sizeof nomes - len - 1);
      break;
    }
  }
  if (nomes[0]) strncat(nomes, ")", sizeof nomes - strlen(nomes) - 1);
  int len = snprintf(texto, tam, i18n("%d fontes torrent ocultas%s."), qtd, nomes);
  if (len >= 0 && (size_t)len < tam)
    snprintf(texto + len, tam - (size_t)len, " %s", p2p > 0
      ? (!debrid ? i18n("Ligue o P2P em Ajustes.")
                        : i18n("Ligue o P2P em Ajustes ou conecte uma conta de debrid."))
      : i18n("Conecte uma conta de debrid."));
  return 1;
}

unsigned stream_lista_geracao(void) {
  unsigned g;
  pthread_mutex_lock(&verTrava);
  g = listaGeracao;
  pthread_mutex_unlock(&verTrava);
  return g;
}

int stream_resolver_escolhida(int i, unsigned geracao, char *url, unsigned nu,
                              char *servico, unsigned ns, int *pct) {
  char infoHash[48], fontes[sizeof lista->fontes];
  int fileIdx, r, viaP2P = 0;
  if (servico && ns) servico[0] = 0;
  if (url && nu) url[0] = 0;
  if (!url || !nu) return 0;
  pthread_mutex_lock(&verTrava);
  if (listaGeracao != geracao || i < 0 || i >= n) {
    pthread_mutex_unlock(&verTrava);
    return -1;
  }
  if (!stream_filtro_permite(&lista[i])) {
    pthread_mutex_unlock(&verTrava);
    return 0;
  }
  // Ja resolvida (pelo automatico, ou por uma escolha anterior desta lista):
  // e a url pronta, sem ir a rede.
  if (lista[i].url[0] && (!lista[i].infoHash[0] || !fontefalha_ativa() ||
                          !debrid_ativo() || lista[i].urlP2P || lista[i].debridServico > 0)) {
    snprintf(url, nu, "%s", lista[i].url);
    if (servico && ns && lista[i].debridServico > 0)
      snprintf(servico, ns, "%s", debrid_servico_nome(lista[i].debridServico - 1));
    pthread_mutex_unlock(&verTrava);
    return 1;
  }
  snprintf(infoHash, sizeof infoHash, "%s", lista[i].infoHash);
  snprintf(fontes, sizeof fontes, "%s", lista[i].fontes);
  fileIdx = lista[i].fileIdx;
  pthread_mutex_unlock(&verTrava);
  if (!infoHash[0]) return 0;

  r = debrid_resolver_escolhido(infoHash, fileIdx, url, nu, servico, ns, pct);
  // SEM DEBRID QUE RESOLVA (sem chave, ou a conta recusou): o servidor P2P
  // experimental, se a pessoa ligou. "Baixando" (2) NAO cai aqui: o debrid ja
  // tem o torrent na conta e o certo e esperar por ele, nao abrir um segundo
  // caminho para o mesmo arquivo.
  if (r == 0 && p2p_ativo()) {
    if (p2p_resolver(infoHash, fileIdx, fontes, url, nu) == P2P_OK) {
      r = 1; viaP2P = 1;
      if (servico && ns) servico[0] = 0;
    }
    else { url[0] = 0; r = STREAM_P2P_FALHOU; }
  }
  if (r == 1) {
    pthread_mutex_lock(&verTrava);
    // A url do motor embutido NAO fica na lista: ela morre quando outro
    // torrent e pedido (um por vez) ou o player fecha, e escolher esta fonte
    // de novo tem de passar pelo motor outra vez.
    if (listaGeracao != geracao || i >= n) r = -1;
    else {
      lista[i].urlP2P = viaP2P;
      lista[i].debridServico = viaP2P ? 0 : debrid_servico_por_nome(servico) + 1;
      if (!viaP2P) cacheConfirmar(&lista[i]);
      if (!p2pmotor_e_url(url)) snprintf(lista[i].url, sizeof lista[i].url, "%s", url);
      else lista[i].url[0] = 0;
    }
    pthread_mutex_unlock(&verTrava);
    if (r < 0) url[0] = 0;
  } else if (r == STREAM_P2P_FALHOU) {
    printf("[fonte] %d torrent escolhido nao abriu no servidor P2P (erro %d)\n", i,
           p2p_ultimo_erro());
  } else if (r == DEBRID_BAIXANDO) {
    pthread_mutex_lock(&verTrava);
    if (listaGeracao == geracao && i < n) {
      lista[i].emCache = 0;
      lista[i].cacheNativo = 0;
      lista[i].cacheNegado = 1;
      lista[i].foraCache = 1;
      atomic_fetch_add(&folhaRevisao, 1);
      atomic_store(&foraCacheFoco, i);
    }
    pthread_mutex_unlock(&verTrava);
    printf("[fonte] %d torrent escolhido esta baixando no %s (%d%%)\n", i,
           servico && servico[0] ? servico : "debrid", pct ? *pct : -1);
  } else {
    printf("[fonte] %d torrent escolhido nao resolveu no debrid\n", i);
  }
  return r;
}

// UMA LINHA QUE EXPLICA A ESCOLHA (R9): vencedora, por que ela ficou na frente,
// o orcamento do StreamFit com a confianca dele, e a vice. Em ingles, como o
// resto do log de diagnostico novo. So le a lista; nunca muda a escolha.
static void faixaPontos(const Stream *s, char *dst, size_t tam) {
  static const char *const hdrNome[] = { "SDR", "HDR", "HDR10", "HDR10+", "DV" };
  snprintf(dst, tam, "%dp %s%s%s%s%s", s->altura, hdrNome[nivelHdr(s)], s->mp4 ? " mp4" : "",
           s->foraCache ? " uncached" : " cache-unconfirmed", ehPlugin(s) ? " plugin" : " addon",
           !cabeNaAltura(s) ? " over-cap" : foraDaFaixaTamanho(s) == 1 ? " over-size"
           : foraDaFaixaTamanho(s) == 2 ? " under-size" : "");
}
static void logarEscolha(int escolhida, int pref, int modoPrimeira) {
  char a[96], b[96] = "none", fit[96];
  int vice = -1, i, k;
  long pv = 0, pe;
  StreamfitResultado r;
  const Stream *w;
  int foraTam = 0, tamMax = ajustes_tamanho_max_gb(), tamMin = ajustes_tamanho_min_gb();
  char tam[64] = "off";
  pthread_mutex_lock(&verTrava);
  if (escolhida < 0 || escolhida >= n) { pthread_mutex_unlock(&verTrava); return; }
  w = &lista[escolhida];
  for (k = 0; k < n; k++) if (foraDaFaixaTamanho(&lista[k])) foraTam++;
  if (tamMax || tamMin) {
    if (tamMax && tamMin > tamMax) tamMin = 0;   // minimo maior que o maximo e ignorado
    snprintf(tam, sizeof tam, "min=%dGB max=%dGB out-of-range=%d/%d%s", tamMin, tamMax, foraTam, n,
             foraDaFaixaTamanho(w) ? " (winner outside: nothing inside)" : "");
  }
  pe = pontos(w);
  for (k = 0; k < n; k++) {
    long p;
    i = ORD(k);
    if (i == escolhida || foraDoAuto(i)) continue;
    p = pontos(&lista[i]);
    if (vice < 0 || p > pv) { vice = i; pv = p; }
  }
  faixaPontos(w, a, sizeof a);
  if (vice >= 0) faixaPontos(&lista[vice], b, sizeof b);
  r = fitAutoResultado(w);
  if (r.razao == SF_BITRATE_ESTIMADO)
    snprintf(fit, sizeof fit, "%s need=%.0fkbps budget=%dkbps (%d samples)",
             r.classe == SF_PESADA ? "heavy" : "fits", r.necessarioKbps, r.otimoKbps, r.amostras);
  else
    snprintf(fit, sizeof fit, "unknown (%s, quality not downgraded)",
             r.razao == SF_SEM_REDE ? "no network epoch" : r.razao == SF_SEM_TAMANHO ? "no exact size" :
             r.razao == SF_SEM_DURACAO ? "no runtime" : r.razao == SF_SEM_HOST ? "no host" : "no measurement");
  printf("[fonte] auto pick: \"%s\" [%s] points=%ld reason=%s | prefs: priority=%s hdr=%s dv=%s | size=%s | fit=%s | runner-up=",
         w->rotulo, a, pe, escolhida == pref ? "remembered for this title" : modoPrimeira ? "first in addon order"
         : "best score (resolution > HDR > release/bitrate/audio > cached > addon over plugin)",
         ordemDoAddon() ? "addon-order" : ajustes_fonte_prioridade() == 1 ? "max-quality" : ajustes_fonte_prioridade() == 2 ? "smoothness" : "balanced",
         ajustes_fonte_hdr() == 1 ? "indifferent" : ajustes_fonte_hdr() == 2 ? "avoid" : "prefer",
         ajustes_dolby_vision() ? "on" : "off", tam, fit);
  if (vice >= 0) printf("\"%s\" [%s] points=%ld\n", lista[vice].rotulo, b, pv);
  else printf("none\n");
  // POR QUE ELA VENCEU, parcela por parcela (fontenota_explicar): so campos
  // derivados — nenhuma URL, chave de debrid ou texto cru da fonte.
  { FonteNota nw, nr;
    char ew[256], er[256] = "none";
    const char *lp = idiomaPreferidoFonte();
    notaDe(w, &nw); fontenota_explicar(&nw, ew, sizeof ew);
    if (vice >= 0) { notaDe(&lista[vice], &nr); fontenota_explicar(&nr, er, sizeof er); }
    printf("[fonte] auto pick evidence: winner {%s} | runner-up {%s} | lang-pref=%s runtime=%.0fs\n",
           ew, er, lp[0] ? lp : "off", duracaoDaLista()); }
  pthread_mutex_unlock(&verTrava);
}

// Fonte pronta no debrid para conferir junto com outras: tem link tocavel, o
// addon nao a marcou como fora do cache e nao e torrent. Chamada com verTrava.
static int prontaNoDebrid(int i, void *u) {
  (void)u;
  return i >= 0 && i < n && lista[i].url[0] && !lista[i].foraCache && !soP2P(&lista[i]);
}

// A ordem/qualidade continua sendo a das regras de fontes. A politica nova
// agrupa esta fila por servico e instancia do addon, sem o teto antigo de
// sondas e sem excluir um hash inteiro quando so um servico recusou o link.
void stream_falha_identidade(const Stream *s, char *dst, unsigned tam) {
  if (!dst || !tam) return;
  dst[0] = 0;
  if (!s) return;
  if (s->infoHash[0]) {
    char hash[sizeof s->infoHash];
    unsigned j;
    for (j = 0; j + 1 < sizeof hash && s->infoHash[j]; j++)
      hash[j] = (char)tolower((unsigned char)s->infoHash[j]);
    hash[j] = 0;
    snprintf(dst, tam, "%s:%d", hash, s->fileIdx);
  } else snprintf(dst, tam, "%s\n%s", s->url, s->cabecalhos);
}
static int falhaCandidatas(unsigned geracao, int escolhida, int primeira, FonteFalhaCandidata **saida,
                           Stream **fontes, int *quantidade) {
  int total, nf = 0, pref = -1, livres = 0;
  int *ordem = NULL, *fila = NULL, *rk = NULL;
  long *pts = NULL;
  unsigned char *acima = NULL, *excl = NULL;
  signed char *grp = NULL;
  Stream *copia = NULL;
  FonteFalhaCandidata *c = NULL;
  FonteRegraCfg escopo = regraCfg();
  *saida = NULL; *fontes = NULL; *quantidade = 0;
  pthread_mutex_lock(&verTrava);
  if (geracao != listaGeracao) { pthread_mutex_unlock(&verTrava); return 0; }
  total = n;
  if (!total) { pthread_mutex_unlock(&verTrava); return 1; }
  ordem = malloc(sizeof *ordem * (size_t)total);
  fila = malloc(sizeof *fila * (size_t)total);
  rk = malloc(sizeof *rk * (size_t)total);
  pts = malloc(sizeof *pts * (size_t)total);
  acima = calloc((size_t)total, 1); excl = calloc((size_t)total, 1);
  grp = malloc(sizeof *grp * (size_t)total);
  copia = malloc(sizeof *copia * (size_t)total);
  c = calloc((size_t)total, sizeof *c);
  if (!ordem || !fila || !rk || !pts || !acima || !excl || !grp || !copia || !c) goto fim;
  memcpy(copia, lista, sizeof *copia * (size_t)total);
  for (int q = 0; q < total; q++) {
    int i = ORD(q);
    const Stream *s = &lista[i];
    ordem[q] = i;
    if (!ordemDoAddon() && i == preferida && fonteregra_no_escopo(&escopo, ehPlugin(s))) pref = q;
    pts[q] = pontos(s); acima[q] = (unsigned char)acimaDoTetoAuto(s);
    // A marca historica nao sabe qual debrid falhou. Aplicar a mesma marca a
    // outro servico esconderia justamente a alternativa que a pessoa pediu.
    // O addon pode estar dizendo "fora de cache no TB"; isso nao responde
    // pelo RD/PM/AD. Hash nativo passa apenas pelo resolvedor cache-only da
    // rota escolhida. URL direta fora de cache continua fora do automatico.
    excl[q] = (unsigned char)(s->urlP2P || (s->foraCache && !s->infoHash[0]) || ehInformativa(s) || excedeDecoder(s) ||
                 (!s->infoHash[0] && (automaticaExcluida(i) || fontesmortas_idade(s) >= 0)));
    grp[q] = (signed char)grupoDe(i);
    // Escolha explicita continua podendo tocar fora das regras do automatico.
    // As alternativas conservam os filtros; somente esta linha e preferida.
    if (i == escolhida) {
      pref = q; grp[q] = 0;
      excl[q] = primeira ? 0 : (unsigned char)(s->urlP2P || excedeDecoder(s));
    }
    rk[q] = fonteregra_ordem_rank(s->provedor);
    if (!excl[q]) livres++;
  }
  if (lgMp4Primeiro()) mp4PrimeiroNaFaixa(ordem, pts, grp, excl, total);
  nf = fonteauto_fila_o(ajustes_fonte_primeira() ? FONTEAUTO_PRIMEIRA : FONTEAUTO_MELHOR,
                       total, pref, pts, acima, excl, grp, rk,
                       ajustes_fonte_ordem_uso(), total, fila);
  regraBloqueou = !nf && livres > 0;
  for (int q = 0; q < nf; q++) {
    int i = ordem[fila[q]];
    const Stream *s = &copia[i];
    size_t tam = s->infoHash[0] ? sizeof s->infoHash + 32 : strlen(s->url) + strlen(s->cabecalhos) + 2;
    char *id = malloc(tam);
    if (!id) {
      for (int j = 0; j < q; j++) free((void *)c[j].identidade);
      nf = 0; goto fim;
    }
    stream_falha_identidade(s, id, (unsigned)tam);
    c[q].indice = i; c[q].nativa = s->infoHash[0] != 0;
    c[q].filtro = s->filtro;
    c[q].ordemAddon = s->addonOrdem;
    snprintf(c[q].addon, sizeof c[q].addon, "%s", s->addonChave);
    c[q].identidade = id;
  }
  *saida = c; c = NULL; *fontes = copia; copia = NULL; *quantidade = nf;
fim:
  pthread_mutex_unlock(&verTrava);
  free(ordem); free(fila); free(rk); free(pts); free(acima); free(excl); free(grp);
  free(copia); free(c);
  return *fontes != NULL;
}
static int falhaCancelada(unsigned geracao, int (*cancelado)(void *), void *ctx) {
  int mudou;
  if (cancelado && cancelado(ctx)) return 1;
  pthread_mutex_lock(&verTrava);
  mudou = geracao != listaGeracao;
  pthread_mutex_unlock(&verTrava);
  return mudou;
}
// Preview the same policy without consuming a route or interrupting playback.
int stream_falha_tem_proxima(const FonteFalhaSessao *sessao, unsigned geracao) {
  FonteFalhaSessao *copia = fontefalha_sessao_clonar(sessao);
  FonteFalhaCandidata *c = NULL;
  Stream *fontes = NULL;
  FonteFalhaRota rota;
  int nc = 0, tem = 0;
  if (copia && falhaCandidatas(geracao, -1, 0, &c, &fontes, &nc))
    tem = fontefalha_proxima(copia, c, nc, 1, &rota) == FONTEFALHA_PROXIMA;
  for (int i = 0; i < nc; i++) free((void *)c[i].identidade);
  free(c); free(fontes); fontefalha_sessao_liberar(copia);
  return tem;
}
int stream_falha_verificar(FonteFalhaSessao *sessao, unsigned geracao, int escolhida,
                           int (*cancelado)(void *), void *ctx,
                           int *indice, int *servico, char *url, unsigned tam) {
  FonteFalhaCandidata *c = NULL;
  Stream *fontes = NULL;
  int nc = 0, resultado = FONTEFALHA_FIM;
  if (indice) *indice = -1;
  if (servico) *servico = FONTEFALHA_DIRETA;
  if (url && tam) url[0] = 0;
  if (!sessao || !url || !tam || falhaCancelada(geracao, cancelado, ctx) ||
      !falhaCandidatas(geracao, escolhida, fontefalha_tentativas(sessao) == 0,
                       &c, &fontes, &nc)) return FONTEFALHA_FIM;
  for (;;) {
    FonteFalhaRota r;
    char resolvida[NV_MEDIA_URL_MAX] = "", fim[NV_MEDIA_URL_MAX], mime[96] = "";
    long corpo = -1;
    int ok = 0, fora = 0;
    if (falhaCancelada(geracao, cancelado, ctx)) break;
    resultado = fontefalha_proxima(sessao, c, nc, addons_estado() != ADD_BUSCANDO, &r);
    if (resultado != FONTEFALHA_PROXIMA) break;
    const Stream *s = &fontes[r.indice];
    if (!fontefalha_tentar(sessao, &c[r.candidata], r.servico)) { resultado = FONTEFALHA_FIM; break; }
    if (falhaCancelada(geracao, cancelado, ctx)) { resultado = FONTEFALHA_FIM; break; }
    if (r.servico >= 0) {
      ok = debrid_resolver_servico_cache(r.servico, s->infoHash, s->fileIdx,
                                         resolvida, sizeof resolvida, &fora);
      if (!debrid_servico_disponivel(r.servico)) fontefalha_provedor_recusado(sessao, r.servico);
    } else if (s->infoHash[0]) {
      ok = debrid_resolver_cache(s->infoHash, s->fileIdx, resolvida, sizeof resolvida, &fora);
    } else if (s->url[0] && resolverUrl(s->url, s->cabecalhos, 10, fim, sizeof fim,
                                      mime, sizeof mime, &corpo) &&
               !naovideo_mime(mime, fim, corpo) && !enderecoDeAviso(fim) &&
               !playlistVazia(fim, s->cabecalhos)) {
      snprintf(resolvida, sizeof resolvida, "%s", fim); ok = 1;
    }
    if (falhaCancelada(geracao, cancelado, ctx)) { resultado = FONTEFALHA_FIM; break; }
    if (!ok || !resolvida[0]) continue;
    // Dedup da URL final acontece antes de qualquer abertura do pipeline.
    if (strlen(resolvida) >= tam || !fontefalha_url_registrar(sessao, resolvida)) continue;
    snprintf(url, tam, "%s", resolvida);
    if (indice) *indice = r.indice;
    if (servico) *servico = r.servico;
    resultado = FONTEFALHA_PROXIMA;
    break;
  }
  for (int q = 0; q < nc; q++) free((void *)c[q].identidade);
  free(c); free(fontes);
  return resultado;
}
// Immutable release identity: URLs, request headers and CDN tokens are deliberately
// excluded. This contract is shared by the renewal lookup and final publication.
static NvFonteId fonteIdP1(const Stream *s) {
  NvFonteId id = { s->addonChave, s->infoHash, s->fileIdx, s->arquivo,
                   s->rotulo, s->tamanhoBytes, s->bingeGroup };
  return id;
}
int stream_vod_renovar(const AddonsConsulta *consulta, const char *id, const char *tipo,
                       int indice, unsigned geracao, int (*cancelado)(void *), void *ctx,
                       Stream *saida) {
  Stream antiga, *fontes = NULL;
  if (!saida || falhaCancelada(geracao, cancelado, ctx)) return 0;
  pthread_mutex_lock(&verTrava);
  int ok = nv_stream_id_valid(id) && !strcmp(alvoLista,id) && geracao == listaGeracao && indice >= 0 && indice < n && !lista[indice].urlP2P;
  if (ok) antiga = lista[indice];
  pthread_mutex_unlock(&verTrava);
  if (!ok) return 0;
  int total = addons_consulta_consultar(consulta, id, tipo, 4, cancelado, ctx, &fontes);
  int achou = -1;
  for (int i = 0; i < total; i++) {
    const Stream *s = &fontes[i];
    if (!antiga.addonChave[0] || strcmp(antiga.addonChave, s->addonChave)) continue;
    // Renewal may change only transport URL/headers, never the accepted release.
    NvFonteId antigo = fonteIdP1(&antiga), novo = fonteIdP1(s);
    if (!nv_fonte_mesma_liberacao(&antigo, &novo)) continue;
    if (achou >= 0) { achou = -1; break; } // Ambiguous releases must not resume another file.
    achou = i;
  }
  ok = achou >= 0 && !falhaCancelada(geracao, cancelado, ctx);
  if (ok) {
    *saida = fontes[achou];
    if (saida->infoHash[0]) {
      int fora = 0, servico = antiga.debridServico - 1;
      ok = servico >= 0 ? debrid_resolver_servico_cache(servico, saida->infoHash, saida->fileIdx,
                                                     saida->url, sizeof saida->url, &fora)
                        : debrid_resolver_cache(saida->infoHash, saida->fileIdx,
                                               saida->url, sizeof saida->url, &fora);
      saida->debridServico = antiga.debridServico;
    }
    ok = ok && saida->url[0] && !falhaCancelada(geracao, cancelado, ctx);
  }
  free(fontes);
  return ok;
}
int stream_vod_renovada_aplicar(int indice, unsigned geracao, const Stream *fonte, uint64_t sessao) {
  if (!fonte || !fonte->url[0] || !nv_perfil_sessao_travar(sessao)) return 0;
  pthread_mutex_lock(&verTrava);
  int ok = geracao == listaGeracao && indice >= 0 && indice < n;
  if (ok) {
    NvFonteId antigo = fonteIdP1(&lista[indice]), novo = fonteIdP1(fonte);
    ok = nv_fonte_mesma_liberacao(&antigo, &novo);
  }
  if (ok) { lista[indice] = *fonte; atomic_fetch_add(&folhaRevisao, 1); }
  pthread_mutex_unlock(&verTrava);
  nv_perfil_sessao_destravar();
  return ok;
}
int stream_falha_renovar(int indice, unsigned geracao, int servico,
                         int (*cancelado)(void *), void *ctx, char *url, unsigned tam) {
  Stream s;
  char resolvida[NV_MEDIA_URL_MAX] = "";
  int fora = 0, ok;
  if (!url || !tam || falhaCancelada(geracao, cancelado, ctx)) return 0;
  url[0] = 0;
  pthread_mutex_lock(&verTrava);
  ok = geracao == listaGeracao && indice >= 0 && indice < n &&
       lista[indice].infoHash[0] && !lista[indice].urlP2P;
  if (ok) s = lista[indice];
  pthread_mutex_unlock(&verTrava);
  if (!ok || falhaCancelada(geracao, cancelado, ctx)) return 0;
  ok = servico >= 0
       ? debrid_resolver_servico_cache(servico, s.infoHash, s.fileIdx,
                                       resolvida, sizeof resolvida, &fora)
       : debrid_resolver_cache(s.infoHash, s.fileIdx, resolvida, sizeof resolvida, &fora);
  if (!ok || !resolvida[0] || strlen(resolvida) >= tam ||
      falhaCancelada(geracao, cancelado, ctx)) return 0;
  snprintf(url, tam, "%s", resolvida);
  return 1;
}

// Snapshot de uma lista que pertence ao proximo episodio. A UI avalia as
// regras antes de despachar; o worker le somente essa copia e a sua politica.
struct StreamPreparo {
  Stream *fontes;
  FonteFalhaCandidata *candidatas;
  int n, nc, teto, falhaAtiva;
  FonteFalhaSessao *politica;
  FonteFiltroConfig filtro;
  DebridContexto debrid;
  uint64_t configuracao;
  uint64_t sessaoPerfil;
};
static uint64_t preparoMarca(uint64_t h, const void *dados, size_t n) {
  const unsigned char *p = dados;
  while (n--) { h ^= *p++; h *= UINT64_C(1099511628211); }
  return h;
}
uint64_t stream_preparo_config_atual(void) {
  FonteFalhaConfig cfg = {0}; DebridContexto contexto = {0};
  fontefalha_config(&cfg); debrid_contexto_capturar(&contexto);
  int a[] = { ajustes_fonte_preparar(), ajustes_fonte_precarregar(), ajustes_fonte_manual(),
    ajustes_fonte_primeira(), ajustes_fonte_escopo(), ajustes_fonte_regex_modo(),
    ajustes_fonte_usar_outros(), ajustes_fonte_ordem_uso(), ajustes_fonte_prioridade(),
    ajustes_fonte_hdr(), ajustes_dolby_vision(), ajustes_dv_mkv(), ajustes_dolby_atmos(),
    ajustes_tamanho_min_gb(), ajustes_tamanho_max_gb(), ajustes_buffer_preset(),
    ajustes_cache_seek_mb(), ajustes_fonte_conferir_varias(), ajustes_fonte_tocar_conferindo(),
    ajustes_fonte_idioma_audio() };
  unsigned versao = fonteregra_versao();
  uint64_t sessaoPerfil = nv_perfil_sessao_ler();
  uint64_t h = preparoMarca(UINT64_C(14695981039346656037), &cfg, sizeof cfg);
  h = preparoMarca(h, a, sizeof a);
  h = preparoMarca(h, &versao, sizeof versao);
  h = preparoMarca(h, &contexto.sessao, sizeof contexto.sessao);
  // O TLS capturado nao pode resolver depois de uma nova busca foreground.
  h = preparoMarca(h, &contexto.busca, sizeof contexto.busca);
  h = preparoMarca(h, &sessaoPerfil, sizeof sessaoPerfil);
  for (int i = 0; i < DEBRID_N; i++)
    h = preparoMarca(h, contexto.chave[i], strlen(contexto.chave[i]) + 1);
  const char *qualidade = ajustes_qualidade();
  h = preparoMarca(h, qualidade, strlen(qualidade));
  const char *idioma = idiomaPreferidoFonte();
  h = preparoMarca(h, idioma, strlen(idioma));
  // Capacidade de hardware participa dos filtros. Erros aprendidos da lista
  // atual nao invalidam o proximo episodio nem sao instalados por ele.
  h = preparoMarca(h, decoder4k, sizeof decoder4k);
  return h;
}
int stream_preparo_contexto_atual(const StreamPreparo *p) {
  return p && nv_perfil_sessao_atual(p->sessaoPerfil) && p->configuracao == stream_preparo_config_atual();
}
void stream_preparo_liberar(StreamPreparo *p) {
  if (!p) return;
  for (int i = 0; i < p->nc; i++) free((void *)p->candidatas[i].identidade);
  free(p->candidatas); free(p->fontes);
  fontefalha_sessao_liberar(p->politica);
  memset(&p->debrid, 0, sizeof p->debrid);
  free(p);
}
const Stream *stream_preparo_lista(const StreamPreparo *p, int *total) {
  if (total) *total = p ? p->n : 0;
  return p ? p->fontes : NULL;
}
Stream *stream_preparo_tomar_lista(StreamPreparo *p, int *total) {
  if (total) *total = p ? p->n : 0;
  if (!p) return NULL;
  Stream *fontes = p->fontes; p->fontes = NULL; p->n = 0;
  return fontes;
}
typedef struct {
  const Stream *fontes;
  const int *ordem;
  const signed char *grupo;
  const unsigned char *excl;
  int n, melhor, lg;
} PreparoQualidade;
static int preparoGrupoSemPerda(int i, int forte, void *u) {
  const PreparoQualidade *p = u;
  int q;
  for (q = 0; q < p->n && p->ordem[q] != i; q++) {}
  if (q == p->n || p->excl[q] || p->grupo[q] < 0) return 0;
  if (p->melhor < 0 || p->melhor == i) return 1;
  // Como stream_grupo_sem_perda: resolucao nao conta; na mesma resolucao vale
  // a regra de evidencia (Code Geass), menos para o mesmo bingeGroup (forte).
  const Stream *s = &p->fontes[i], *melhor = &p->fontes[p->melhor];
  if (!forte && !ajustes_fonte_primeira() && ajustes_fonte_prioridade() != 2 && s->altura == melhor->altura &&
      notaComparavel(s) + STREAM_MEMORIA_MARGEM < notaComparavel(melhor)) return 0;
  return !(p->lg && s->altura == melhor->altura && stream_e_mp4(melhor) && !stream_e_mp4(s));
}
void stream_preparo_definir_episodio(StreamPreparo *p, int t, int e) {
  if (p) { p->debrid.temporada = t; p->debrid.episodio = e; }
}
StreamPreparo *stream_preparo_criar_alvo_titulo(const Stream *fontes, int total, int preferidaNext, const char *alvo, const char *titulo) {
  if (!fontes || total <= 0 || (alvo && *alvo && !nv_stream_id_valid(alvo))) return NULL;
  if (ordemDoAddon()) preferidaNext = -1;
  StreamPreparo *p = calloc(1, sizeof *p);
  int *ordem = NULL, *fila = NULL, *rank = NULL;
  long *pts = NULL;
  unsigned char *acima = NULL, *excl = NULL;
  signed char *grupo = NULL;
  FonteFalhaConfig cfg = {0}; FonteRegraCfg escopo = regraCfg();
  int pref = -1;
  unsigned disponiveis = 0;
  if (!p) return NULL;
  p->sessaoPerfil = nv_perfil_sessao_ler();
  if (!nv_perfil_sessao_atual(p->sessaoPerfil)) goto erro;
  p->fontes = malloc((size_t)total * sizeof *p->fontes);
  if (!p->fontes) goto erro;
  int resolverNativo = debrid_ativo() || p2p_ativo(), preferidaNormal = -1;
  for (int i = 0; i < total; i++) if (fontes[i].url[0] || resolverNativo) {
    if (i == preferidaNext) preferidaNormal = p->n;
    p->fontes[p->n] = fontes[i]; p->fontes[p->n].selosPacoteVer = 0;
    filtroCompletar(&p->fontes[p->n++]);
    p->fontes[p->n - 1].filtro.naoVod = fontefalha_addon_ao_vivo(p->fontes[p->n - 1].addonChave);
  }
  // Mesma normalizacao do setter da lista em foreground. O indice da
  // vencedora e da politica ja nasce no vetor que sera instalado no Next.
  total = p->n; preferidaNext = preferidaNormal; fontes = p->fontes;
  if (!total) goto erro;
  p->n = total; p->configuracao = stream_preparo_config_atual();
  debrid_contexto_capturar(&p->debrid); fontefalha_config(&cfg);
  p->filtro = cfg.filtro;
  p->falhaAtiva = cfg.provedores || cfg.addons;
  p->teto = p->falhaAtiva ? 0 : fonteauto_tentativas(ajustes_fonte_primeira() ? FONTEAUTO_PRIMEIRA : FONTEAUTO_MELHOR, 8);
  for (int i = 0; i < DEBRID_N; i++) if (debrid_servico_disponivel(i)) disponiveis |= 1u << i;
  p->politica = fontefalha_sessao_nova(&cfg, disponiveis, preferidaNext);
  p->candidatas = calloc((size_t)total, sizeof *p->candidatas);
  ordem = malloc((size_t)total * sizeof *ordem); fila = malloc((size_t)total * sizeof *fila);
  rank = malloc((size_t)total * sizeof *rank); pts = malloc((size_t)total * sizeof *pts);
  acima = calloc((size_t)total, 1); excl = calloc((size_t)total, 1); grupo = malloc((size_t)total);
  if (!p->politica || !p->fontes || !p->candidatas || !ordem || !fila || !rank || !pts || !acima || !excl || !grupo) goto erro;
  // Mesma ordem final dos addons, independente da ordem de chegada.
  for (int i = 0; i < total; i++) {
    int q = i;
    while (q > 0 && fontes[ordem[q-1]].addonOrdem > fontes[i].addonOrdem) { ordem[q] = ordem[q-1]; q--; }
    ordem[q] = i;
  }
  for (int q = 0; q < total; q++) {
    int i = ordem[q]; const Stream *s = &fontes[i];
    pts[q] = pontosDoAlvo(s, alvo ? alvo : ""); acima[q] = acimaDoTetoAuto(s);
    excl[q] = !fontefiltro_permite(&p->filtro, &s->filtro) ||
              s->urlP2P || (s->foraCache && !s->infoHash[0]) || ehInformativa(s) || excedeDecoder(s) ||
              (!s->infoHash[0] && fontesmortas_idade(s) >= 0);
    grupo[q] = grupoDaFonte(&escopo, s); rank[q] = fonteregra_ordem_rank(s->provedor);
    if (i == preferidaNext && fonteregra_no_escopo(&escopo, ehPlugin(s))) pref = q;
  }
  if (lgMp4Primeiro()) mp4PrimeiroNasFontes(fontes, alvo ? alvo : "", ordem, pts, grupo, excl, total);
  int nc = fonteauto_fila_o(ajustes_fonte_primeira() ? FONTEAUTO_PRIMEIRA : FONTEAUTO_MELHOR,
            total, pref, pts, acima, excl, grupo, rank, ajustes_fonte_ordem_uso(), total, fila);
  if (!ordemDoAddon() && preferidaNext < 0 && titulo && titulo[0]) {
    PreparoQualidade qualidade = {fontes, ordem, grupo, excl, total,
                                 nc > 0 ? ordem[fila[0]] : -1, lgMp4Primeiro()};
    // O preparo e sempre do PROXIMO episodio: primeiro o bingeGroup da fonte
    // que esta tocando (fontepref.h, Next), depois a memoria do titulo.
    int lembrada = fontepref_escolher_lista_next(titulo, fontes, total, preparoGrupoSemPerda, &qualidade);
    if (lembrada >= 0 && fonteregra_no_escopo(&escopo, ehPlugin(&fontes[lembrada]))) {
      for (int q = 0; q < total; q++) if (ordem[q] == lembrada) { pref = q; break; }
      // A politica de providers tambem recebe a preferida da lista propria.
      fontefalha_sessao_liberar(p->politica);
      p->politica = fontefalha_sessao_nova(&cfg, disponiveis, lembrada);
      if (!p->politica) goto erro;
      nc = fonteauto_fila_o(ajustes_fonte_primeira() ? FONTEAUTO_PRIMEIRA : FONTEAUTO_MELHOR,
              total, pref, pts, acima, excl, grupo, rank, ajustes_fonte_ordem_uso(), total, fila);
    }
  }
  for (int q = 0; q < nc; q++) {
    int i = ordem[fila[q]]; const Stream *s = &fontes[i];
    char identidade[sizeof s->url + sizeof s->cabecalhos + 2];
    stream_falha_identidade(s, identidade, sizeof identidade);
    FonteFalhaCandidata *c = &p->candidatas[p->nc];
    c->identidade = strdup(identidade);
    if (!c->identidade) goto erro;
    c->indice = i; c->nativa = s->infoHash[0] != 0; c->ordemAddon = s->addonOrdem;
    c->filtro = s->filtro;
    snprintf(c->addon, sizeof c->addon, "%s", s->addonChave); p->nc++;
  }
  free(ordem); free(fila); free(rank); free(pts); free(acima); free(excl); free(grupo);
  return p;
erro:
  free(ordem); free(fila); free(rank); free(pts); free(acima); free(excl); free(grupo);
  stream_preparo_liberar(p); return NULL;
}
StreamPreparo *stream_preparo_criar_alvo(const Stream *fontes,int total,int preferidaNext,const char *alvo) {
  // An opaque target alone cannot prove its catalogue title.
  return stream_preparo_criar_alvo_titulo(fontes,total,preferidaNext,alvo,NULL);
}
StreamPreparo *stream_preparo_criar(const Stream *fontes, int total, int preferidaNext) {
  return stream_preparo_criar_alvo(fontes, total, preferidaNext, "");
}
int stream_preparo_resolver(StreamPreparo *p, int (*cancelado)(void *), void *ctx,
                            Stream *fonte, int *indice, FonteFalhaSessao **politica) {
  int resultado = 0;
  if (indice) *indice = -1;
  if (politica) *politica = NULL;
  if (!p || !fonte || !p->politica) return 0;
  debrid_contexto_entrar(&p->debrid);
  for (;;) {
    if (!nv_perfil_sessao_atual(p->sessaoPerfil) || (cancelado && cancelado(ctx))) { resultado = -1; break; }
    if (p->teto && fontefalha_tentativas(p->politica) >= p->teto) break;
    FonteFalhaRota r;
    if (fontefalha_proxima(p->politica, p->candidatas, p->nc, 1, &r) != FONTEFALHA_PROXIMA) break;
    const Stream *s = &p->fontes[r.indice];
    char url[NV_MEDIA_URL_MAX] = "", fim[NV_MEDIA_URL_MAX], mime[96] = "";
    long corpo = -1; int fora = 0, ok = 0;
    if (!fontefalha_tentar(p->politica, &p->candidatas[r.candidata], r.servico)) break;
    if (!nv_perfil_sessao_atual(p->sessaoPerfil) || (cancelado && cancelado(ctx))) { resultado = -1; break; }
    if (r.servico >= 0) {
      ok = debrid_resolver_servico_cache(r.servico, s->infoHash, s->fileIdx, url, sizeof url, &fora);
      if (!debrid_servico_disponivel(r.servico)) fontefalha_provedor_recusado(p->politica, r.servico);
    } else if (s->infoHash[0]) ok = debrid_resolver_cache(s->infoHash, s->fileIdx, url, sizeof url, &fora);
    else if (s->url[0] && resolverUrl(s->url, s->cabecalhos, 10, fim, sizeof fim, mime, sizeof mime, &corpo) &&
             !naovideo_mime(mime, fim, corpo) && !enderecoDeAviso(fim) && !playlistVazia(fim, s->cabecalhos)) {
      snprintf(url, sizeof url, "%s", fim); ok = 1;
    }
    if (!nv_perfil_sessao_atual(p->sessaoPerfil) || (cancelado && cancelado(ctx))) { resultado = -1; break; }
    if (!ok || !url[0] || !fontefalha_url_registrar(p->politica, url)) continue;
    *fonte = *s; snprintf(fonte->url, sizeof fonte->url, "%s", url);
    fonte->debridServico = r.servico + 1; fonte->urlP2P = 0;
    if (s->infoHash[0]) cacheConfirmar(fonte);
    p->fontes[r.indice] = *fonte;
    if (indice) *indice = r.indice;
    if (politica && p->falhaAtiva) { *politica = p->politica; p->politica = NULL; }
    resultado = 1; break;
  }
  debrid_contexto_sair();
  if (resultado == 0 && politica && p->falhaAtiva) { *politica = p->politica; p->politica = NULL; }
  return resultado;
}

int stream_preparo_renovar(StreamPreparo *p, int indice, int (*cancelado)(void *),
                           void *ctx, Stream *fonte) {
  if (!p || !p->fontes || !fonte || indice < 0 || indice >= p->n ||
      !nv_perfil_sessao_atual(p->sessaoPerfil) || (cancelado && cancelado(ctx))) return 0;
  const Stream *s = &p->fontes[indice];
  if (!fontefiltro_permite(&p->filtro, &s->filtro)) return 0;
  char url[NV_MEDIA_URL_MAX] = "", fim[NV_MEDIA_URL_MAX], mime[96] = "";
  int ok = 0, fora = 0;
  long corpo = -1;
  debrid_contexto_entrar(&p->debrid);
  if (s->infoHash[0]) {
    int servico = s->debridServico - 1;
    ok = servico >= 0
       ? debrid_resolver_servico_cache(servico, s->infoHash, s->fileIdx, url, sizeof url, &fora)
       : debrid_resolver_cache(s->infoHash, s->fileIdx, url, sizeof url, &fora);
  } else if (s->url[0] && resolverUrl(s->url, s->cabecalhos, 10, fim, sizeof fim, mime, sizeof mime, &corpo) &&
             !naovideo_mime(mime, fim, corpo) && !enderecoDeAviso(fim) && !playlistVazia(fim, s->cabecalhos)) {
    snprintf(url, sizeof url, "%s", fim); ok = 1;
  }
  debrid_contexto_sair();
  if (!ok || !url[0] || !nv_perfil_sessao_atual(p->sessaoPerfil) || (cancelado && cancelado(ctx))) return 0;
  *fonte = *s; snprintf(fonte->url, sizeof fonte->url, "%s", url);
  if (s->infoHash[0]) cacheConfirmar(fonte);
  p->fontes[indice] = *fonte;
  return 1;
}
int stream_preparo_continuar(StreamPreparo *p, FonteFalhaSessao **politica) {
  if (!p || !p->fontes) return 0;
  if (politica && *politica) {
    fontefalha_sessao_liberar(p->politica);
    p->politica = *politica; *politica = NULL;
  }
  return p->politica != NULL;
}
FonteFalhaSessao *stream_preparo_tomar_politica(StreamPreparo *p) {
  if (!p) return NULL;
  FonteFalhaSessao *politica = p->politica; p->politica = NULL;
  return politica;
}

int stream_falha_aplicar_sessao(int indice, unsigned geracao, int servico,
                              const char *url, uint64_t sessao) {
  int ok = 0;
  if (!nv_perfil_sessao_travar(sessao)) return 0;
  pthread_mutex_lock(&verTrava);
  if (nv_perfil_sessao_atual(sessao) && geracao == listaGeracao &&
      indice >= 0 && indice < n && url && *url &&
      strlen(url) < sizeof lista[indice].url) {
    memmove(lista[indice].url, url, strlen(url) + 1);
    lista[indice].debridServico = servico + 1;
    lista[indice].urlP2P = 0;
    if (lista[indice].infoHash[0]) cacheConfirmar(&lista[indice]);
    ok = 1;
  }
  pthread_mutex_unlock(&verTrava);
  nv_perfil_sessao_destravar();
  return ok;
}
int stream_falha_aplicar(int indice, unsigned geracao, int servico, const char *url) {
  return stream_falha_aplicar_sessao(indice, geracao, servico, url,
                                   nv_perfil_sessao_ler());
}

int stream_primeira_boa_sessao(int tentativas, uint64_t sessao) {
  int fila[VER_MAX], nf, q, tocadas = 0, escolhida, total, pref, livres = 0, kk;
  int motivos[MOT_N] = {0};
  int modo = ajustes_fonte_primeira() ? FONTEAUTO_PRIMEIRA : FONTEAUTO_MELHOR;
  long *pts;
  unsigned char *acima, *excl;
  signed char *grp;
  int *rk, ordemUso = ajustes_fonte_ordem_uso();
  Conferencia c = { .antecipada = -1, .sessao = sessao };
  fontefalha_filtro(&c.filtro);
  Uint32 tVerif = 0;
  tentativas = fonteauto_tentativas(modo, tentativas);
  pthread_mutex_lock(&verTrava);
  if (!nv_perfil_sessao_atual(sessao)) { pthread_mutex_unlock(&verTrava); return -1; }
  total = n;
  pref = preferida;
  c.geracao = listaGeracao;
  if (total < 1) { pthread_mutex_unlock(&verTrava); return -1; }
  if (tentativas > total) tentativas = total;
  if (tentativas > VER_MAX) tentativas = VER_MAX;
  pts = malloc(sizeof *pts * (size_t)total);
  acima = calloc((size_t)total, 1);
  excl = calloc((size_t)total, 1);
  grp = calloc((size_t)total, 1);
  rk = calloc((size_t)total, sizeof *rk);
  regraBloqueou = 0;
  if (!pts || !acima || !excl || !grp || !rk) {
    pthread_mutex_unlock(&verTrava);
    free(pts); free(acima); free(excl); free(grp); free(rk);
    return -1;
  }
  // A FILA E MONTADA NA ORDEM DE EXIBICAO (#221) e traduzida de volta para
  // indice: o desempate de fonteauto_fila ("o de menor indice, que e a ordem
  // do addon") so vale se a posicao for a da lista inteira, e nao a de chegada.
  { int *ordem = malloc(sizeof *ordem * (size_t)total), posPref = -1;
    FonteRegraCfg cfgEscopo = regraCfg();
    if (!ordem) {
      pthread_mutex_unlock(&verTrava);
      free(pts); free(acima); free(excl); free(grp); free(rk);
      return -1;
    }
    for (q = 0; q < total; q++) {
      int i = ORD(q);
      ordem[q] = i;
      // A lembrada entra na frente da fila, mas nunca fora do escopo: plugin
      // escolhido a mao num dia nao toca sozinho com "so add-ons" (bloqueador
      // 2.0.3).
      if (!ordemDoAddon() && i == pref && fonteregra_no_escopo(&cfgEscopo, ehPlugin(&lista[i]))) posPref = q;
      pts[q] = pontos(&lista[i]);
      acima[q] = (unsigned char)acimaDoTetoAuto(&lista[i]);
      int mot = motivoForaDoAuto(i, &c.filtro);
      excl[q] = (unsigned char)(mot != MOT_FICA);
      motivos[mot]++;
      grp[q] = (signed char)grupoDe(i);
      rk[q] = fonteregra_ordem_rank(lista[i].provedor);
      if (!excl[q]) livres++;
    }
    // LG: o MP4 da mesma faixa na frente, a mesma regra do automatico.
    if (lgMp4Primeiro()) mp4PrimeiroNaFaixa(ordem, pts, grp, excl, total);
    pthread_mutex_unlock(&verTrava);
    nf = fonteauto_fila_o(modo, total, posPref, pts, acima, excl, grp, rk, ordemUso, tentativas, fila);
    for (q = 0; q < nf; q++) fila[q] = ordem[fila[q]];
    free(ordem); }
  free(pts); free(acima); free(excl); free(grp); free(rk);
  if (nf < 1) {
    // Nenhuma candidata: dizer por que (so contagens, sem URL) para o log da TV.
    if (livres == 0 && total > 0)
      printf("[fonte] auto-play: 0 de %d candidata(s); fora do automatico: excluida=%d filtro=%d fora-de-cache=%d informativa=%d decoder=%d morta=%d\n",
             total, motivos[MOT_EXCLUIDA], motivos[MOT_FILTRO], motivos[MOT_FORA_CACHE], motivos[MOT_INFORMATIVA],
             motivos[MOT_DECODER], motivos[MOT_MORTA]);
    // Havia fonte, mas as regras de Ajustes nao deixam nenhuma (#202).
    if (livres > 0) {
      pthread_mutex_lock(&verTrava);
      if (nv_perfil_sessao_atual(c.sessao) && listaGeracao == c.geracao) regraBloqueou = 1;
      pthread_mutex_unlock(&verTrava);
      printf("[fonte] auto-play: %d fonte(s), nenhuma passa nas regras (permitidos/regex); abrindo a lista\n", livres);
    }
    return -1;
  }

  // TOCAR ENQUANTO CONFERE: a primeira da fila so e aberta no player desde ja
  // quando ja tem link tocavel (nada de torrent a resolver no debrid antes) e
  // o ajuste esta ligado. A conferencia dela segue logo abaixo, a mesma.
  c.rodada = fa_rodada_atual();
  if (ajustes_fonte_tocar_conferindo()) {
    pthread_mutex_lock(&verTrava);
    if (nv_perfil_sessao_atual(c.sessao) && listaGeracao == c.geracao && fila[0] < n && lista[fila[0]].url[0] &&
        !soP2P(&lista[fila[0]]))
      c.antecipada = fila[0];
    pthread_mutex_unlock(&verTrava);
    if (c.antecipada >= 0 && nv_perfil_sessao_travar(c.sessao)) {
      fa_publicar(c.rodada, c.antecipada, c.geracao); nv_perfil_sessao_destravar();
    }
  }
  marco("fonte: verificacao inicio");
  tVerif = SDL_GetTicks();
  // CONFERIR VARIAS AO MESMO TEMPO (ligado de fabrica): so as primeiras da fila
  // (ate 3) que ja estao PRONTAS no debrid (nao `foraCache`, nao torrent) sao
  // conferidas juntas, escolhida a primeira que serve NA ORDEM DA FILA
  // (fonteparalela.h). Conferir uma fonte em cache nao baixa nada, entao nao ha
  // arquivo extra no painel; a primeira fora do cache corta a corrida e dai em
  // diante tudo segue em serie, uma por vez (#130).
  kk = 0;
  if (ajustes_fonte_conferir_varias() && nf >= 2 && modo == FONTEAUTO_MELHOR) {
    pthread_mutex_lock(&verTrava);
    if (nv_perfil_sessao_atual(c.sessao) && listaGeracao == c.geracao)
      kk = fonteparalela_prefixo(fila, nf, 3, prontaNoDebrid, NULL);
    pthread_mutex_unlock(&verTrava);
  }
  if (kk >= 2) {
    int t1 = 0, t2 = 0;
    printf("[fonte] conferencia paralela %d\n", kk);
    fflush(stdout);
    ConfDona *d = malloc(sizeof *d);
    if (d) {
      d->c.sessao = c.sessao; d->c.geracao = c.geracao; d->c.rodada = c.rodada; d->c.antecipada = c.antecipada;
      d->c.filtro = c.filtro;
      atomic_init(&d->c.abortou, (int)c.abortou);
      atomic_init(&d->refs, 2);
      escolhida = fonteparalela_soltando(fila, nf, kk, verificarOuParar, falhouUma, &d->c, &t1,
                                         20000, soltarConf);
      tocadas = t1;
      if (escolhida < 0 && !d->c.abortou && nf > kk) {
        escolhida = fonteauto_primeira(fila + kk, nf - kk, verificarOuParar, falhouUma, &d->c, &t2);
        tocadas += t2;
      }
      if (d->c.abortou) c.abortou = 1;
      soltarConf(d);
    } else
      escolhida = fonteauto_primeira(fila, nf, verificarOuParar, falhouUma, &c, &tocadas);
  } else
  escolhida = fonteauto_primeira(fila, nf, verificarOuParar, falhouUma, &c, &tocadas);
  pthread_mutex_lock(&verTrava);
  if (c.abortou || !nv_perfil_sessao_atual(c.sessao) || listaGeracao != c.geracao ||
      (escolhida >= 0 && (escolhida >= n || excedeDecoder(&lista[escolhida])))) escolhida = -1;
  pthread_mutex_unlock(&verTrava);
  marco(escolhida >= 0 ? "fonte: verificacao ok" : "fonte: verificacao sem resultado");
  // QUANTO CUSTOU A VERIFICACAO, DEBRID INCLUIDO (#202): o log so tinha a conta
  // das candidatas. Entre a decisao e o primeiro quadro e a maior fatia do
  // inicio (3,8 a 7,4 s de mediana no D1) e nao se separava.
  printf("[fonte] verificacao/debrid em %u ms (%d candidata(s))\n",
         (unsigned)(SDL_GetTicks() - tVerif), tocadas);
  printf("[fonte] verificacao (%s): %d de %d candidata(s) conferida(s)%s\n",
         modo == FONTEAUTO_PRIMEIRA ? "primeira da lista" : "melhor fonte",
         tocadas, nf, c.abortou ? ", lista trocada no meio" : "");
  if (escolhida >= 0) { printf("[fonte] %d ok\n", escolhida); logarEscolha(escolhida, pref, modo == FONTEAUTO_PRIMEIRA); }
#ifdef NV_VIDAA
  // QUAIS REGRAS DA TABELA DA VIDAA PESARAM na fonte escolhida — sem isto a
  // pontuacao e uma caixa preta quando alguem perguntar "por que tocou este
  // MKV e nao aquele MP4 4K". So imprime as que BATERAM (a maioria das
  // fontes nao bate regra nenhuma, e "nenhuma" tambem e informacao).
  if (escolhida >= 0 && escolhida < n) {
    const Stream *s = &lista[escolhida];
    char motivos[256] = "";
    size_t u = 0;
    unsigned k;
    for (k = 0; k < N_REGRAS_VIDAA; k++) {
      if (!REGRAS_VIDAA[k].bate(s)) continue;
      int esc = snprintf(motivos + u, sizeof motivos - u, "%s%s(%+ld)",
                          u ? "; " : "", REGRAS_VIDAA[k].nome, REGRAS_VIDAA[k].pontos);
      if (esc < 0 || (size_t)esc >= sizeof motivos - u) break;
      u += (size_t)esc;
    }
    printf("[fonte] vidaa: regras em %d: %s\n", escolhida, motivos[0] ? motivos : "nenhuma");
  }
#endif
  { FonteRegraCfg c = regraCfg();
    if (escolhida >= 0 && (fonteregra_ativa(&c) || ordemUso)) {
      static const char *const ESC_[3] = { "all", "addons-only", "plugins-only" };
      static const char *const RX[3] = { "off", "require", "prefer" };
      // Grupo = (permitida 0 | os outros FR_GRUPO_OUTROS) + condicoes falhas.
      static const char *const GR[4] = { "allowed+match", "allowed", "other+match", "other" };
      int g = grupoDe(escolhida), gi = g < 0 ? -1 : (g >= FR_GRUPO_OUTROS ? 2 : 0) + (g % FR_GRUPO_OUTROS ? 1 : 0);
      static const char *const OU[3] = { "off", "tie-break", "strict" };
      printf("[fonte] auto-play rules: order=%s(%d) scope=%s addons=%d plugins=%d regex=%s(%s) others=%s -> winner %s\n",
             OU[ordemUso], fonteregra_ordem_n(), ESC_[c.escopo], fonteregra_n(0), fonteregra_n(1), RX[c.regexModo],
             fonteregra_regex_estado() > 0 ? "ok" : fonteregra_regex_estado() < 0 ? "invalid, ignored" : "empty",
             c.usarOutros ? "on" : "off", gi >= 0 ? GR[gi] : "remembered");
    } }
  return escolhida;
}

// BOA O SUFICIENTE PARA NAO ESPERAR O RESTO (#221): dentro do teto, em cache
// no debrid, com link (nao P2P) e na resolucao do teto — 4K quando o teto e
// "Automatica". E a faixa de cima da pontuacao: um addon que ainda nao
// respondeu so passaria na frente dela com MP4/Dolby Vision/Atmos, que sao
// desempates dentro da mesma resolucao.
static int boaParaJa(const Stream *s) {
  int teto = alturaMax();
  if (!cabeNoTeto(s) || s->foraCache || soP2P(s)) return 0;
  return s->altura >= (teto ? teto : 2160);
}

static int pendenteAntesCb(int addon, void *u) { (void)u; return addons_pendente_antes(addon); }

int stream_primeira_boa(int tentativas) {
  return stream_primeira_boa_sessao(tentativas, nv_perfil_sessao_ler());
}

int stream_auto_pode_decidir(int preferida, int prefPendente, int prazoPassou, int instantaneo) {
  FonteautoParcial p;
  long *pts; unsigned char *acima, *excl, *boa; int *ad;
  signed char *grp;
  int *rk;
  int q, total, r, posPref = -1;
  FonteRegraCfg rc = regraCfg();
  memset(&p, 0, sizeof p);
  pthread_mutex_lock(&verTrava);
  total = n;
  if (total < 1) { pthread_mutex_unlock(&verTrava); return 0; }
  pts = malloc(sizeof *pts * (size_t)total);
  acima = calloc((size_t)total, 1); excl = calloc((size_t)total, 1);
  boa = calloc((size_t)total, 1); ad = malloc(sizeof *ad * (size_t)total);
  grp = calloc((size_t)total, 1);
  rk = calloc((size_t)total, sizeof *rk);
  if (!pts || !acima || !excl || !boa || !ad || !grp || !rk) {
    pthread_mutex_unlock(&verTrava);
    free(pts); free(acima); free(excl); free(boa); free(ad); free(grp); free(rk);
    return 0;
  }
  for (q = 0; q < total; q++) {
    int i = ORD(q);
    if (i == preferida) posPref = q;
    pts[q] = pontos(&lista[i]);
    acima[q] = (unsigned char)acimaDoTetoAuto(&lista[i]);
    excl[q] = (unsigned char)foraDoAuto(i);
    boa[q] = (unsigned char)boaParaJa(&lista[i]);
    ad[q] = chave ? (int)(chave[i] >> 16) : 0;
    grp[q] = (signed char)grupoDe(i);
    rk[q] = fonteregra_ordem_rank(lista[i].provedor);
  }
  if (lgMp4Primeiro()) mp4PrimeiroNaFaixa(NULL, pts, grp, excl, total);
  pthread_mutex_unlock(&verTrava);
  p.modo = ajustes_fonte_primeira() ? FONTEAUTO_PRIMEIRA : FONTEAUTO_MELHOR;
  p.total = total; p.preferida = ordemDoAddon() ? -1 : posPref;
  p.prefPendente = !ordemDoAddon() && prefPendente;
  p.prazoPassou = prazoPassou;
  p.pontos = pts; p.acimaTeto = acima; p.excluida = excl; p.boa = boa;
  p.addon = ad; p.pendenteAntes = pendenteAntesCb;
  p.grupo = grp; p.instantaneo = instantaneo;
  p.pendenteGrupoMin = addons_pendente_grupo_min(pendenteGrupoCb, &rc);
  // SO OS ADD-ONS QUE O AUTOMATICO PODE USAR seguram a decisao (dono, 16/10):
  // um add-on fora de "Fontes do auto-play" ainda respondendo nao faz "Todos os
  // add-ons" esperar — as fontes dele nunca seriam escolhidas. Sem regras de
  // escopo, todo add-on conta, como antes. pendenteGrupoMin ja e o menor grupo
  // entre os pendentes PERMITIDOS (99 = nenhum).
  p.algumPendente = p.pendenteGrupoMin < 99;
  p.rank = rk; p.ordemUso = ajustes_fonte_ordem_uso();
  p.pendenteRankMin = p.ordemUso == FR_ORDEM_ESTRITA ? addons_pendente_grupo_min(pendenteRankCb, &rc) : 99;
  p.esperaTodos = ajustes_fonte_prazo_ms() < 0;
  r = fonteauto_pode_decidir(&p);
  free(pts); free(acima); free(excl); free(boa); free(ad); free(grp); free(rk);
  return r;
}

int stream_n_candidatas(void) {
  int i, k = 0;
  pthread_mutex_lock(&verTrava);
  for (i = 0; i < n; i++) if (!foraDoAuto(i)) k++;
  pthread_mutex_unlock(&verTrava);
  return k;
}

// A PRIMEIRA FONTE DE CANAL QUE ESTA VIVA, conferida em paralelo e por
// PLAYLIST, nao por pipeline.
//
// MEDIDO na LG, canal da FrostView com seis candidatas mortas: o canal ia
// DIRETO para a primeira da lista e o watchdog de app.c dava 12 s a cada uma
// antes de passar para a proxima — 12, 24, 36, 48, 60 s no log, quase dois
// minutos ate tocar. E o prazo nao pode ser curto: 12 s e o que um canal VIVO
// leva para abrir num 4K pesado.
//
// O barato aqui e que uma fonte morta se denuncia em MEIO SEGUNDO: o proxy
// responde 200 com uma playlist de 98 bytes, cabecalho e nenhum segmento (ver
// playlistVazia). Entao, em vez de esperar o pipeline falhar, pergunta-se a
// playlist — as candidatas em paralelo, e a primeira viva vai para o player.
//
// ORDEM DA LISTA, e nao pontuacao: para canal ao vivo o addon ja manda
// FHD/HD/SD ordenado, e essa ordem e o ranking dele. (O caminho de filme, em
// stream_primeira_boa, continua por pontuacao.)
//
// NAO chama rede_url_final: o link de canal nao passa por debrid nem por
// redirecionamento de expiracao, e aquela chamada custa outro pedido com
// timeout de 10 s. Aqui o unico pedido e o da propria playlist, com 5 s.
// 8 fios e nao 4: a conferencia inteira precisa caber numa rodada so, senao a
// segunda leva outro CANAL_PRAZO_S. Sao pedidos de poucos KB.
#define CANAL_FIOS   8
// 3 s. MEDIDO na LG: canal vivo devolve a playlist em 0,5 s; o proxy que
// pendurou nao devolve em 5, 12 nem 30 (curl do proprio aparelho: `http=000`,
// zero byte). Esperar mais so adia o inevitavel — e este prazo entra INTEIRO no
// tempo que a pessoa fica olhando para a tela preta quando o canal esta fora.
#define CANAL_PRAZO_S 3
typedef struct {
  char url[NV_MEDIA_URL_MAX], cabecalhos[512];
  int altura, cabe, preferida, tsContinuo;
} CanalCandidata;
typedef struct CanalConferencia {
  unsigned geracao;
  uint64_t sessao;
  int prox, n, total;
  volatile int cancelar;
  CanalCandidata *candidatas;
  unsigned char *classes;
  pthread_mutex_t trava;
  struct CanalConferencia *proxima;
} CanalConferencia;
static CanalConferencia *canalConferencias;
static int classeEscolhida;
// A FILA INTEIRA, e nao so a primeira. MEDIDO na C9 em 25/09 (HBO Mundi,
// FrostView, 7 fontes): a sonda deu 2 "mortas" (a 4K entre elas) e 5 mudas,
// escolheu a 1 e o watchdog seguia `canalFonteIdx + 1` — 1, 2, 3... e a 0,
// que era a UNICA que abria (11,8 s ate loadCompleted, escolhida a mao na
// folha), nunca entrava. Agora a sonda deixa a ordem de tentativa pronta e o
// watchdog anda por ela; a morta vai para o fim, mas vai.
#define CANAL_ORDEM_MAX 64
static int canalOrdem[CANAL_ORDEM_MAX], canalOrdemN;
static unsigned char canalOrdemClasse[CANAL_ORDEM_MAX];
static unsigned canalOrdemGeracao;
static uint64_t canalOrdemSessao;
static int canalInformativa;
static void cancelarConferenciasSemTrava(void) {
  for (CanalConferencia *c = canalConferencias; c; c = c->proxima)
    __atomic_store_n(&c->cancelar, 1, __ATOMIC_RELEASE);
  canalOrdemN = canalInformativa = classeEscolhida = 0;
  regraBloqueou = 0;
}
static int canalCancelado(const CanalConferencia *c) {
  return __atomic_load_n(&c->cancelar, __ATOMIC_ACQUIRE) || !nv_perfil_sessao_atual(c->sessao);
}

// Acima disto, resposta sem segmento e INCERTA, nao morta (ver fioCanal).
#define CANAL_MORTA_MAX_B 4096

// So o TIPO do corpo, para o log — nunca o conteudo: playlist de canal traz
// usuario e senha do provedor nas urls dos segmentos.
static const char *tipoCorpo(const char *c) {
  if (strstr(c, "#EXTM3U")) return "m3u";
  if (strstr(c, "<MPD") || strstr(c, "<mpd")) return "mpd";
  if (strstr(c, "<html") || strstr(c, "<HTML") || strstr(c, "<!DOCTYPE") ||
      strstr(c, "<!doctype")) return "html";
  if (c[0] == '{' || c[0] == '[') return "json";
  return "outro";
}

static void *fioCanal(void *u) {
  CanalConferencia *c = u;
  for (;;) {
    int meu;
    pthread_mutex_lock(&c->trava);
    if (canalCancelado(c) || c->prox >= c->n) { pthread_mutex_unlock(&c->trava); return NULL; }
    meu = c->prox++;
    pthread_mutex_unlock(&c->trava);
    const CanalCandidata *a = &c->candidatas[meu];
    if (!a->url[0]) { c->classes[meu] = 2; continue; }
    const char *vetor[8];
    char copia[512];
    int nc = 0;
    if (a->cabecalhos[0]) {
      char *l, *ctx = NULL;
      snprintf(copia, sizeof copia, "%s", a->cabecalhos);
      for (l = strtok_r(copia, "\n", &ctx); l && nc < 7; l = strtok_r(NULL, "\n", &ctx)) vetor[nc++] = l;
    }
    vetor[nc] = NULL;
    RedeMedida medida = {0};
    // Continuous TS never ends: abort at the prefix, closing curl's socket.
    RedeControle controle = { .max_bytes = 65536, .cancelado = &c->cancelar };
    if (canalCancelado(c)) return NULL;
    char *corpo = rede_baixar_medido_controle(a->url, CANAL_PRAZO_S, nc ? vetor : NULL, &controle, &medida);
    if (canalCancelado(c) || medida.cancelado) { free(corpo); return NULL; }
    long tamanho = corpo ? medida.bytes : 0;
    c->candidatas[meu].tsContinuo = corpo && medida.status >= 200 && medida.status < 300 &&
      tamanho > 376 && (unsigned char)corpo[0] == 0x47 &&
      (unsigned char)corpo[188] == 0x47 && (unsigned char)corpo[376] == 0x47;
    // Header refusals are uncertain on WGT: AVPlay can send headers XHR cannot.
    if (corpo && medida.status >= 400 && a->cabecalhos[0]) {
      c->classes[meu] = 1;
      printf("[fonte] %d respondeu HTTP %d, mas o addon exige cabecalho: quem decide e o player\n", meu, medida.status);
    } else if (!corpo) {
      c->classes[meu] = 3;
      printf("[fonte] %d muda: playlist nao respondeu em %ds\n", meu, CANAL_PRAZO_S);
    } else if (a->tsContinuo || strstr(corpo, "#EXTINF") || strstr(corpo, "#EXT-X-STREAM-INF")) c->classes[meu] = 1;
    else if (tamanho > CANAL_MORTA_MAX_B) {
      c->classes[meu] = 4;
      printf("[fonte] %d incerta: %ld B sem segmento (%s); quem decide e o player\n", meu, tamanho, tipoCorpo(corpo));
    } else {
      c->classes[meu] = 2;
      printf("[fonte] %d morta: playlist com %ld B e nenhum segmento (%s)\n", meu, tamanho, tipoCorpo(corpo));
    }
    free(corpo);
  }
}

// Altura de uma fonte de canal: a que o parser leu (2160/1080/720) ou a MARCA
// do rotulo/descricao (FHD, HD, SD), que e como as listas de canal dizem.
static int alturaCanal(const Stream *s) {
  int a = s->altura;
  if (!a) a = nv_res_do_texto(s->rotulo);
  if (!a) a = nv_res_do_texto(s->descricao);
  return a;
}

int stream_canal_primeira_viva_sessao(int tentativas, uint64_t sessao) {
  CanalConferencia c = { .sessao = sessao };
  pthread_t fios[CANAL_FIOS];
  int criados = 0, escolhida = -1, q;
  pthread_mutex_init(&c.trava, NULL);
  pthread_mutex_lock(&verTrava);
  c.total = n; c.geracao = listaGeracao;
  if (c.total < 1 || !nv_perfil_sessao_atual(sessao)) {
    pthread_mutex_unlock(&verTrava); pthread_mutex_destroy(&c.trava); return -1;
  }
  if (tentativas < 1 || tentativas > c.total) tentativas = c.total;
  c.n = tentativas;
  c.candidatas = calloc((size_t)c.n, sizeof *c.candidatas);
  c.classes = calloc((size_t)c.n, 1);
  if (!c.candidatas || !c.classes) {
    pthread_mutex_unlock(&verTrava); free(c.candidatas); free(c.classes); pthread_mutex_destroy(&c.trava); return -1;
  }
  int alvo = nv_res_opcao_altura(ajustes_livetv_resolucao());
  for (q = 0; q < c.n; q++) {
    CanalCandidata *a = &c.candidatas[q];
    snprintf(a->url, sizeof a->url, "%s", lista[q].url);
    snprintf(a->cabecalhos, sizeof a->cabecalhos, "%s", lista[q].cabecalhos);
    a->altura = alturaCanal(&lista[q]); a->cabe = cabeNoTeto(&lista[q]);
    a->preferida = nv_res_preferida(a->altura, alvo);
  }
  c.proxima = canalConferencias; canalConferencias = &c;
  pthread_mutex_unlock(&verTrava);
  marco("canal: conferindo playlists");
  for (q = 0; q < CANAL_FIOS && q < c.n; q++)
    if (pthread_create(&fios[criados], NULL, fioCanal, &c) == 0) criados++;
  if (!criados) fioCanal(&c);
  for (q = 0; q < criados; q++) pthread_join(fios[q], NULL);
  int atual = nv_perfil_sessao_travar(sessao);
  pthread_mutex_lock(&verTrava);
  CanalConferencia **link = &canalConferencias;
  while (*link && *link != &c) link = &(*link)->proxima;
  if (*link) *link = c.proxima;
  if (atual && !canalCancelado(&c) && listaGeracao == c.geracao) {
    // Publish only after all probe workers (and their connections) have exited.
    for (q = 0; q < c.n; q++) lista[q].tsContinuo = c.candidatas[q].tsContinuo;
    static const unsigned char ordemClasse[] = {1, 4, 3, 2};
    canalOrdemN = 0;
    for (int cl = 0; cl < 4; cl++)
      for (int t = 1; t >= 0; t--)
        for (int pr = 1; pr >= 0; pr--)
          for (q = 0; q < c.n && canalOrdemN < CANAL_ORDEM_MAX; q++)
            if (c.classes[q] == ordemClasse[cl] && c.candidatas[q].cabe == t && c.candidatas[q].preferida == pr) {
              canalOrdemClasse[canalOrdemN] = c.classes[q]; canalOrdem[canalOrdemN++] = q;
            }
    for (q = c.n; q < c.total && canalOrdemN < CANAL_ORDEM_MAX; q++) {
      canalOrdemClasse[canalOrdemN] = 0; canalOrdem[canalOrdemN++] = q;
    }
    canalOrdemGeracao = c.geracao; canalOrdemSessao = c.sessao; canalInformativa = 0;
    for (q = 0; q < c.n; q++) if (c.classes[q] == 1) canalInformativa = 1;
    if (canalOrdemN && canalOrdemClasse[0] != 2) escolhida = canalOrdem[0];
    classeEscolhida = escolhida >= 0 ? c.classes[escolhida] : 0;
  }
  pthread_mutex_unlock(&verTrava);
  if (atual) nv_perfil_sessao_destravar();
  free(c.candidatas); free(c.classes); pthread_mutex_destroy(&c.trava);
  marco(escolhida >= 0 ? "canal: fonte escolhida por playlist" : "canal: nenhuma playlist utilizavel");
  return escolhida;
}
int stream_canal_primeira_viva(int tentativas) {
  return stream_canal_primeira_viva_sessao(tentativas, nv_perfil_sessao_ler());
}
int stream_canal_classe_escolhida(void) {
  int classe;
  pthread_mutex_lock(&verTrava); classe = classeEscolhida; pthread_mutex_unlock(&verTrava);
  return classe;
}
static int ordemValidaSemTrava(void) {
  return canalOrdemN > 0 && canalOrdemGeracao == listaGeracao && nv_perfil_sessao_atual(canalOrdemSessao);
}
int stream_canal_proxima(int atualIdx) {
  int resultado;
  pthread_mutex_lock(&verTrava);
  resultado = atualIdx + 1 < n ? atualIdx + 1 : -1;
  if (ordemValidaSemTrava())
    for (int q = 0; q < canalOrdemN; q++)
      if (canalOrdem[q] == atualIdx) { resultado = q + 1 < canalOrdemN ? canalOrdem[q+1] : -1; break; }
  pthread_mutex_unlock(&verTrava);
  return resultado;
}
int stream_canal_prazo_longo(int idx) {
  int longo = 1;
  pthread_mutex_lock(&verTrava);
  if (ordemValidaSemTrava() && canalInformativa)
    for (int q = 0; q < canalOrdemN; q++)
      if (canalOrdem[q] == idx) { longo = canalOrdemClasse[q] == 1 || canalOrdemClasse[q] == 4; break; }
  pthread_mutex_unlock(&verTrava);
  return longo;
}

// LINHA INFORMATIVA DO ADDON, nao filme. Log da 2.0.0 (Samsung): a lista
// trouxe so "✨ | support the project!" e "Note: Start...", o automatico
// escolheu a primeira (points=0) quatro vezes e o player tentou abrir um link
// de doacao. Fica na folha (a pessoa pode querer abrir), sai do automatico.
// So sem altura e sem tamanho: um filme de verdade com "support" no nome tem
// pelo menos um dos dois.

static unsigned lgMp4LogGer; static int lgMp4LogIdx = -1;
static int automaticoCom(int regras) {
  if (!stream_n()) return -1;
  int melhor = -1, gMelhor = 0, m = 0;
  long maior = 0;
  int lg = regras && lgMp4Primeiro();
  int *idx = lg ? malloc(sizeof *idx * (size_t)n) : NULL;
  long *pts = lg ? malloc(sizeof *pts * (size_t)n) : NULL;
  signed char *grp = lg ? malloc((size_t)n) : NULL;
  if (lg && (!idx || !pts || !grp)) lg = 0;
  // NA ORDEM DE EXIBICAO (#221), que e a da lista inteira: com a lista
  // enchendo por addon o indice e a ordem de CHEGADA, nao a dos addons.
  for (int k = 0; k < n; k++) {
    int i = ORD(k), g = regras ? grupoDe(i) : 0;
    if ((regras ? foraDoAuto(i) : automaticaExcluida(i) || ehInformativa(&lista[i])) || g < 0) continue;
    long p = pontos(&lista[i]);
    if (lg) { idx[m] = i; pts[m] = p; grp[m] = (signed char)g; m++; }
    // O GRUPO das regras (#202) vem antes da pontuacao: permitida primeiro.
    // `>` e nao `>=`: em empate fica o PRIMEIRO da lista, que e a ordem em que
    // o addon devolveu — e ele costuma saber algo que a pontuacao nao ve.
    if (melhor < 0 || g < gMelhor || (g == gMelhor && p > maior)) { maior = p; melhor = i; gMelhor = g; }
  }
  // LG: o MP4 da mesma faixa na frente (mp4PrimeiroNaFaixa). Mesma escolha,
  // agora sobre os pontos ajustados.
  if (lg && m > 1 && mp4PrimeiroNaFaixa(idx, pts, grp, NULL, m)) {
    int antes = melhor;
    melhor = -1;
    for (int q = 0; q < m; q++)
      if (melhor < 0 || grp[q] < gMelhor || (grp[q] == gMelhor && pts[q] > maior)) {
        maior = pts[q]; melhor = idx[q]; gMelhor = grp[q];
      }
    if (melhor != antes && (lgMp4LogGer != listaGeracao || lgMp4LogIdx != melhor)) {
      lgMp4LogGer = listaGeracao; lgMp4LogIdx = melhor;
      printf("[fonte] LG: mp4 primeiro na faixa %s (autoplay+hdr+dv): \"%s\" no lugar de \"%s\"\n",
             nomeFaixa(&lista[melhor]), lista[melhor].rotulo, lista[antes].rotulo);
      fflush(stdout);
    }
  }
  free(idx); free(pts); free(grp);
  return melhor;
}
// As regras de auto-play (#202) sao de filme e serie, como no oficial: canal
// ao vivo escolhe sem elas (stream_automatico_canal).
// A PROXIMA CANDIDATA DO AUTOMATICO, SE A ATUAL FALHAR, NAO E PIOR? (#202)
// Mesma ordem de automaticoCom, sem a atual. "Pior" = menos resolucao ou sem
// o Dolby Vision que a atual tem. Serve ao watchdog de abertura: trocar de
// fonte por demora so e aceitavel quando nao baixa a qualidade — essa decisao
// e da pessoa, nao de um relogio.
int stream_proxima_sem_perda(int atual) {
  int melhor = -1, gMelhor = 0;
  long maior = 0;
  if (atual < 0 || atual >= n) return 0;
  for (int k = 0; k < n; k++) {
    int i = ORD(k), g = grupoDe(i);
    if (i == atual || foraDoAuto(i) || g < 0) continue;
    long p = pontos(&lista[i]);
    if (melhor < 0 || g < gMelhor || (g == gMelhor && p > maior)) { maior = p; melhor = i; gMelhor = g; }
  }
  if (melhor < 0) return 0;
  return lista[melhor].altura >= lista[atual].altura &&
         lista[melhor].dolbyVision >= lista[atual].dolbyVision;
}
// Chamar sob verTrava: tanto lista quanto exib podem ser substituidas pela UI.
static int proximaVODComFiltro(int atualIdx, const FonteFiltroConfig *filtro) {
  // A vencedora inicial pode estar no fim: percorrer TODAS as nao tentadas,
  // na ordem do addon. Falhas anteriores ja estao excluidas nesta lista.
  for (int k = 0; k < n; k++) {
    int i = ORD(k);
    if (i != atualIdx && !foraDoAutoComFiltro(i, filtro) && grupoDe(i) >= 0) return i;
  }
  return -1;
}
static int proximaVODSemTrava(int atualIdx) { return proximaVODComFiltro(atualIdx, NULL); }
int stream_proxima_vod(int atualIdx) {
  int i;
  pthread_mutex_lock(&verTrava);
  i = proximaVODSemTrava(atualIdx);
  pthread_mutex_unlock(&verTrava);
  return i;
}
int stream_verificar_proxima_vod_sessao(int atualIdx, int tentativas, int *conferidas, uint64_t sessao) {
  Conferencia c = { .antecipada = -1, .sessao = sessao };
  fontefalha_filtro(&c.filtro);
  if (conferidas) *conferidas = 0;
  int i = atualIdx;
  c.geracao = stream_lista_geracao();
  // Sem reordenar pela pontuacao nem resolver a mesma URL falhada outra vez.
  // Limita tambem a conferencia: todas mortas nao podem custar dezenas de GETs.
  while (tentativas-- > 0) {
    pthread_mutex_lock(&verTrava);
    if (!nv_perfil_sessao_atual(c.sessao) || listaGeracao != c.geracao) c.abortou = 1;
    i = c.abortou ? -1 : proximaVODComFiltro(atualIdx, &c.filtro);
    pthread_mutex_unlock(&verTrava);
    if (i < 0) break;
    if (conferidas) (*conferidas)++;
    if (verificarOuParar(i, &c)) return c.abortou ? -1 : i;
    pthread_mutex_lock(&verTrava);
    if (!nv_perfil_sessao_atual(c.sessao) || listaGeracao != c.geracao) c.abortou = 1;
    // Sonda ruim nao prova erro de abertura, nem pode excluir na lista nova.
    if (!c.abortou) stream_automatico_excluir(i);
    pthread_mutex_unlock(&verTrava);
    if (c.abortou) break;
  }
  return -1;
}

int stream_verificar_proxima_vod(int atualIdx, int tentativas, int *conferidas) {
  return stream_verificar_proxima_vod_sessao(atualIdx, tentativas, conferidas, nv_perfil_sessao_ler());
}

// A FONTE QUE O AUTOMATICO JA TOCOU pode ser seguida aqui? (fontepref.c, a
// memoria do automatico). A resolucao ja nao conta (dono, 16/10: o que provou
// que toca manda, e uma "4K" de IA nao a tira). Recusa o que o automatico nao
// pode tocar (excluida, aviso do addon, barrada pelas regras do dono), a regra
// do MP4 da LG na mesma resolucao e, na MESMA resolucao, uma release com
// evidencia claramente menor (a regra do Code Geass, abaixo).
int stream_grupo_sem_perda(int i, int forte) {
  int a, gi;
  if (i < 0 || i >= n || automaticaExcluida(i) || ehInformativa(&lista[i])) return 0;
  gi = grupoDe(i);
  if (gi < 0) return 0;
  a = automaticoCom(1);
  if (a < 0 || a == i) return 1;
  if (lgMp4Primeiro() && lista[i].altura == lista[a].altura &&
      stream_e_mp4(&lista[a]) && !stream_e_mp4(&lista[i])) return 0;
  // O mesmo bingeGroup vem primeiro (dono, 16/10): a regra de evidencia nao o
  // tira; a do MP4 da LG (compatibilidade) sim.
  if (forte) return 1;
  // A MEMORIA DO AUTOMATICO NAO PRENDE UMA RELEASE PIOR (Code Geass, 14/10): o
  // WEB-DL de 2 Mbps escolhido num episodio voltava pelo bingeGroup no
  // seguinte, mesmo com um REMUX na lista, porque so resolucao e DV contavam
  // aqui. Na "Melhor fonte" com evidencia (Equilibrio/Qualidade maxima), a
  // lembrada perde quando a do automatico tem evidencia claramente maior na
  // mesma resolucao. A escolha MANUAL (fontepref manual) nao passa por aqui.
  if (!ajustes_fonte_primeira() && ajustes_fonte_prioridade() != 2 && lista[i].altura == lista[a].altura &&
      notaComparavel(&lista[i]) + STREAM_MEMORIA_MARGEM < notaComparavel(&lista[a])) {
    printf("[fonte] auto memory: \"%s\" skipped, \"%s\" has stronger release evidence\n",
           lista[i].rotulo, lista[a].rotulo);
    return 0;
  }
  return 1;
}
static int automaticoPrimeira(void);
int stream_automatico(void) { return ajustes_fonte_primeira() ? automaticoPrimeira() : automaticoCom(1); }
int stream_automatico_canal(void) { return automaticoCom(0); }

// "PRIMEIRA DA LISTA" NA FOLHA: o selo "Melhor para esta TV" e a primeira linha
// diziam a vencedora da PONTUACAO mesmo com a fonte automatica em "Primeira da
// lista", enquanto stream_primeira_boa tocava a primeira na ordem do addon. A
// mesma fila de stream_primeira_boa (fonteauto_fila_o, modo PRIMEIRA, grupos,
// teto e ordem dos add-ons), sem a lembrada — automaticaDaFolha ja a poe na
// frente. Chamar com a lista estavel (fio da tela).
static int automaticoPrimeira(void) {
  int fila[1], nf, q, r = -1, total = n;
  long *pts; unsigned char *acima, *excl; signed char *grp; int *rk, *ordem;
  if (total < 1) return -1;
  pts = calloc((size_t)total, sizeof *pts); acima = calloc((size_t)total, 1);
  excl = calloc((size_t)total, 1); grp = calloc((size_t)total, 1);
  rk = calloc((size_t)total, sizeof *rk); ordem = calloc((size_t)total, sizeof *ordem);
  if (pts && acima && excl && grp && rk && ordem) {
    for (q = 0; q < total; q++) {
      int i = ORD(q);
      ordem[q] = i;
      acima[q] = (unsigned char)acimaDoTetoAuto(&lista[i]);
      excl[q] = (unsigned char)foraDoAuto(i);
      grp[q] = (signed char)grupoDe(i);
      rk[q] = fonteregra_ordem_rank(lista[i].provedor);
    }
    nf = fonteauto_fila_o(FONTEAUTO_PRIMEIRA, total, -1, pts, acima, excl, grp, rk,
                          ajustes_fonte_ordem_uso(), 1, fila);
    if (nf > 0) r = ordem[fila[0]];
  }
  free(pts); free(acima); free(excl); free(grp); free(rk); free(ordem);
  return r;
}
// A que a folha marca como automatica: a do modo em vigor.
static int automaticoDaFolhaModoCalcular(void) {
  return !canalFolha && ajustes_fonte_primeira() ? automaticoPrimeira() : automaticoCom(!canalFolha);
}



static int grupo, filtro, soMp4, soCache, soDub;
// Only the currently focused stream may animate its badge strip.
static int selosAnimFoco = -1;
static unsigned selosAnimGeracao;
static Uint32 selosAnimDesde;

// BOTOES DO CABECALHO. "Sem HDR" so existe onde ha o que renegociar (webOS);
// ver o bloco "TELA PRETA COM AUDIO TOCANDO" em video.h. Oferecer um botao que
// nao faz nada seria pior que nao oferecer: a pessoa aperta, nada muda, e passa
// a duvidar dos outros. "Só MP4" (#91) filtra a lista — permanece na folha.
// Ordem visivel, da esquerda: [Sem HDR] e MP4 como pilulas com rotulo,
// Recarregar e Fechar como discos de icone (Lucide rotate-cw e x).
//
// "EM CACHE" E "DUBLADO" (dono, 02/10, escolheu entre tres): filtros como o
// MP4, e nao grupos — resolucao x HDR/SDR ja da ate 8 grupos, e mais um eixo
// picotaria a lista em grupos de 1 ou 2 fontes. Em cache = o debrid ja tem o
// arquivo (Stream.foraCache e 0), toca agora; Audio = idioma escolhido, ou o
// idioma da interface (que em Automatico acompanha conta/aparelho).
enum { BT_RECARREGAR, BT_SEM_HDR, BT_SO_MP4, BT_CACHE, BT_DUB, BT_FECHAR,
       BT_RECARREGAR_FONTE, BT_N };
// Mixed source lists keep VOD chips; live rows always pass through them.
static int filtrosVisiveisCalcular(void) {
  if (!filtrosVod()) return 0;
  if (!n) return 1;
  for (int i = 0; i < n; i++) if (!lista[i].filtro.naoVod) return 1;
  return 0;
}
static int folhaAuto, folhaVisiveis, folhaContagens[13], folhaBuscaContagens[13], folhaOcultos, folhaBloqueada;
static int filtrosVisiveis(void) { folhaDados(); return folhaVisiveis; }
static int automaticoDaFolhaModo(void) { folhaDados(); return folhaAuto; }
static int botaoDe(int i) {
  (void)i;
  // Official Nuvio TV puts Refresh at the start of the addon-chip row.
  return BT_RECARREGAR;
}
static int nBotoes(void) { return 1; }
static const char *idiomaFiltroAudio(void) {
  return ling_audio_fonte(idioma_iso(ajustes_idioma()));
}
static const char *rotuloBotao(int b) {
  if (b == BT_SEM_HDR) return "Sem HDR";
  if (b == BT_SO_MP4)  return "Só MP4";
  if (b == BT_CACHE)   return "Em cache";
  if (b == BT_DUB) {
    static char rotulo[96];
    const char *pref = idiomaFiltroAudio();
    snprintf(rotulo, sizeof rotulo, i18n("Áudio: %s"), pref[0] ? ling_selo(pref) : i18n("Todos"));
    return rotulo;
  }
  return NULL;
}
static int botaoLigado(int b) {
  return (b == BT_SO_MP4 && soMp4) || (b == BT_CACHE && soCache) || (b == BT_DUB && soDub);
}
static const char *iconeBotao(int b) {
  return b == BT_RECARREGAR ? "aj_rotate-cw" : b == BT_RECARREGAR_FONTE
      ? "pl_rotate-ccw" : b == BT_FECHAR ? "aj_x" : NULL;
}
static char provedores[13][96];
static char provChaves[13][FONTEFALHA_CHAVE];
static unsigned char provEstado[13];
static pthread_mutex_t provTrava = PTHREAD_MUTEX_INITIALIZER;
static int doProvedor(const Stream *s, int p) {
  if (s->addonChave[0] || provChaves[p][0])
    return !strcmp(s->addonChave, provChaves[p]);
  return !strcmp(s->provedor, provedores[p]);
}
static int nProvedores;

static void streamUiProviders(StreamUiJson *b) {
  char nomes[12][96];
  char chaves[12][FONTEFALHA_CHAVE];
  unsigned char estados[12];
  int qtd = 0;
  pthread_mutex_lock(&provTrava);
  for (int i = 1; i < nProvedores && qtd < 12; i++) {
    snprintf(nomes[qtd], sizeof nomes[qtd], "%s", provedores[i]);
    snprintf(chaves[qtd], sizeof chaves[qtd], "%s", provChaves[i]);
    estados[qtd] = provEstado[i];
    qtd++;
  }
  pthread_mutex_unlock(&provTrava);
  streamUiJsonRaw(b, ",\"providers\":[");
  for (int i = 0; i < qtd; i++) {
    if (i) streamUiJsonRaw(b, ",");
    streamUiJsonRaw(b, "{\"key\":");
    streamUiJsonString(b, chaves[i][0] ? chaves[i] : nomes[i]);
    streamUiJsonRaw(b, ",\"name\":");
    streamUiJsonString(b, nomes[i]);
    streamUiJsonFormat(b, ",\"status\":%u}", (unsigned)estados[i]);
  }
  streamUiJsonRaw(b, "]");
}

static int temAudioPreferido(const Stream *s);
// Os chips (MP4, cache, dublado) valem para a lista E para a contagem de cada
// aba; o addon so para a lista.
static int chipsOk(int i) {
  if (lista[i].filtro.naoVod) return 1;
  if (soMp4 && !lista[i].mp4) return 0;
  if (soCache && !cacheConfirmado(&lista[i])) return 0;
  if (soDub && !temAudioPreferido(&lista[i])) return 0;
  return 1;
}
static int passaChips(int i) {
  if (!canalFolha && !stream_filtro_permite(&lista[i])) return 0;
  return chipsOk(i);
}
// QUANTAS FONTES OS FILTROS RAPIDOS ESCONDEM na aba em vista, e quais. Sem isso
// a pessoa liga "Só MP4", esquece, e conclui que so um addon respondeu (#205).
// `nomes` recebe os filtros ligados, ex. "Só MP4, Em cache".
static int chipsOcultos(char *nomes, size_t nn) {
  int k = 0;
  if (nomes && nn) nomes[0] = 0;
  if (filtro < 0 || !(soMp4 || soCache || soDub)) return 0;
  folhaDados();
  k = folhaOcultos;
  if (k && nomes)
    for (int b = 0; b < BT_N; b++)
      if (botaoLigado(b)) {
        size_t l = strlen(nomes);
        snprintf(nomes + l, nn - l, "%s%s", l ? ", " : "", b == BT_DUB ? rotuloBotao(b) : i18n(rotuloBotao(b)));
      }
  return k;
}
// A linha de aviso dos filtros (grupo 2) e o OK nela: tira os tres filtros.
static void limparChips(void) { soMp4 = soCache = soDub = 0; rolagem = 0; velRol = 0; grupo = 1; foco = 0; }
static const char *fraseDicaChips(void) {
  static char frase[256];
  char nomes[128];
  int k = chipsOcultos(nomes, sizeof nomes);
  if (!k) return NULL;
  snprintf(frase, sizeof frase, i18n("Fontes ocultas por %s: %d. Pressione para mostrar todas"), nomes, k);
  return frase;
}
// Lista vazia por culpa dos filtros rapidos: diz isso, em vez de "sem fontes".
static int nFiltrados(void);
static const char *fraseVazioChips(void) {
  static char frase[256];
  char nomes[128];
  if (folhaBusca[0] || !chipsOcultos(nomes, sizeof nomes) || nFiltrados()) return NULL;
  snprintf(frase, sizeof frase, i18n("Os filtros ligados (%s) esconderam todas as fontes."), nomes);
  return frase;
}
static int textoContemBusca(const char *texto, const char *consulta) {
  if (!texto || !consulta || !*consulta) return 0;
  for (; *texto; texto++) {
    const char *a = texto, *b = consulta;
    while (*a && *b && tolower((unsigned char)*a) == tolower((unsigned char)*b)) { a++; b++; }
    if (!*b) return 1;
  }
  return 0;
}
static int passaBusca(int i) {
  const Stream *s;
  const char *p;
  char formato[192] = "";
  if (!folhaBusca[0]) return 1;
  if (i < 0 || i >= n) return 0;
  s = &lista[i];
  if (s->altura > 0) {
    char resolucao[24];
    snprintf(resolucao, sizeof resolucao, "%dp", s->altura);
    snprintf(formato + strlen(formato), sizeof formato - strlen(formato), " %s", resolucao);
    if (s->altura >= 2160) strncat(formato, " 4K UHD", sizeof formato - strlen(formato) - 1);
  }
  if (s->dolbyVision) strncat(formato, " Dolby Vision DolbyVision DV", sizeof formato - strlen(formato) - 1);
  if (s->dolbyAtmos) strncat(formato, " Dolby Atmos DolbyAtmos Atmos", sizeof formato - strlen(formato) - 1);
  if (s->av1) strncat(formato, " AV1", sizeof formato - strlen(formato) - 1);
  if (stream_e_mp4(s)) strncat(formato, " MP4", sizeof formato - strlen(formato) - 1);
  if (s->badges & badges_bit("q-remux")) strncat(formato, " REMUX", sizeof formato - strlen(formato) - 1);
  if (s->badges & badges_bit("q-bluray")) strncat(formato, " BluRay", sizeof formato - strlen(formato) - 1);
  if (s->badges & badges_bit("q-web-dl")) strncat(formato, " WEB-DL", sizeof formato - strlen(formato) - 1);
  if (s->badges & badges_bit("q-webrip")) strncat(formato, " WEBRip", sizeof formato - strlen(formato) - 1);
  // Match every word, but allow each word to occur in a different field.
  // This mirrors the mobile selector's broad, case-insensitive search.
  for (p = folhaBusca; *p;) {
    char termo[TECLADO_MAX + 1];
    size_t k = 0;
    while (*p && isspace((unsigned char)*p)) p++;
    if (!*p) break;
    while (*p && !isspace((unsigned char)*p) && k < sizeof termo - 1) termo[k++] = *p++;
    termo[k] = 0;
    if (!textoContemBusca(s->rotulo, termo) &&
        !textoContemBusca(s->provedor, termo) &&
        !textoContemBusca(s->addonChave, termo) &&
        !textoContemBusca(s->descricao, termo) &&
        !textoContemBusca(s->arquivo, termo) &&
        !textoContemBusca(s->infoHash, termo) &&
        !textoContemBusca(s->audioIdiomas, termo) &&
        !textoContemBusca(s->legendaIdiomas, termo) &&
        !textoContemBusca(formato, termo)) return 0;
    while (*p && !isspace((unsigned char)*p)) p++;
  }
  return 1;
}
static int passaFiltro(int i) {
  if (filtro < 0) return 0;
  if (!passaChips(i) || !passaBusca(i)) return 0;
  if (filtro && !doProvedor(&lista[i], filtro)) return 0;
  return 1;
}

static const char *contagemProvedorAba(int i) {
  if (i <= 0) return NULL;
  if (provEstado[i] == ADDON_ABA_BUSCANDO) return "…";
  if (provEstado[i] == ADDON_ABA_FALHOU) return "0";
  return NULL;
}

static const char *fraseVazioAba(int i) {
  static char frase[192];
  if (i <= 0) return NULL;
  if (provEstado[i] == ADDON_ABA_BUSCANDO) {
    snprintf(frase, sizeof frase, i18n("Buscando fontes em %s…"), provedores[i]);
    return frase;
  }
  if (provEstado[i] == ADDON_ABA_FALHOU) {
    snprintf(frase, sizeof frase, i18n("%s não respondeu."), provedores[i]);
    return frase;
  }
  return NULL;
}

// Abas na ORDEM DE EXIBICAO (a dos addons), e a aba escolhida segue pelo
// NOME: com a lista enchendo (#221) um addon novo pode entrar antes dela.
typedef struct { char nome[96]; char chave[FONTEFALHA_CHAVE]; int ordem, estado; } ProvAba;

static void atualizarProvedores(void) {
  char escolhido[96], chave[FONTEFALHA_CHAVE];
  char destacado[96], destacadoChave[FONTEFALHA_CHAVE];
  ProvAba abas[13];
  AddonAba parcial[ADDONS_MAX + 160];
  int nParcial = addons_parcial_abas(parcial, (int)(sizeof parcial / sizeof *parcial));
  int nAbas = 0;
  snprintf(escolhido, sizeof escolhido, "%s", filtro > 0 && filtro < nProvedores ? provedores[filtro] : "");
  snprintf(chave, sizeof chave, "%s", filtro > 0 && filtro < nProvedores ? provChaves[filtro] : "");
  snprintf(destacado, sizeof destacado, "%s", abaFoco > 0 && abaFoco < nProvedores ? provedores[abaFoco] : "");
  snprintf(destacadoChave, sizeof destacadoChave, "%s", abaFoco > 0 && abaFoco < nProvedores ? provChaves[abaFoco] : "");
  for (int k = 0; k < n; k++) {
    int i = ORD(k), j;
    for (j = 0; j < nAbas; j++)
      if (lista[i].addonChave[0] ? !strcmp(abas[j].chave, lista[i].addonChave) :
          (!abas[j].chave[0] && !strcmp(abas[j].nome, lista[i].provedor))) break;
    if (j == nAbas && nAbas < 12) {
      snprintf(abas[nAbas].nome, sizeof abas[nAbas].nome, "%s", lista[i].provedor);
      snprintf(abas[nAbas].chave, sizeof abas[nAbas].chave, "%s", lista[i].addonChave);
      abas[nAbas].ordem = stream_ordem_addon(i);
      abas[nAbas].estado = ADDON_ABA_PRONTO;
      nAbas++;
    }
  }
  for (int p = 0; p < nParcial; p++) {
    int j;
    for (j = 0; j < nAbas; j++)
      if (parcial[p].chave[0] ? !strcmp(abas[j].chave, parcial[p].chave) :
          (!abas[j].chave[0] && !strcmp(abas[j].nome, parcial[p].nome))) break;
    if (j < nAbas) {
      if (abas[j].estado == ADDON_ABA_PRONTO) continue;
      abas[j].estado = parcial[p].estado;
      continue;
    }
    if (nAbas >= 12) continue;
    snprintf(abas[nAbas].nome, sizeof abas[nAbas].nome, "%s", parcial[p].nome);
    snprintf(abas[nAbas].chave, sizeof abas[nAbas].chave, "%s", parcial[p].chave);
    abas[nAbas].ordem = parcial[p].ordem;
    abas[nAbas].estado = parcial[p].estado;
    nAbas++;
  }
  for (int i = 0; i < nAbas; i++)
    for (int j = i + 1; j < nAbas; j++)
      if (abas[j].ordem < abas[i].ordem) { ProvAba t = abas[i]; abas[i] = abas[j]; abas[j] = t; }
  int mudouProvedores = 0;
  pthread_mutex_lock(&provTrava);
  mudouProvedores = nProvedores != nAbas + 1;
  if (!mudouProvedores) {
    for (int i = 0; i < nAbas; i++) {
      if (strcmp(provedores[i + 1], abas[i].nome) ||
          strcmp(provChaves[i + 1], abas[i].chave) ||
          provEstado[i + 1] != abas[i].estado) {
        mudouProvedores = 1;
        break;
      }
    }
  }
  nProvedores = 1;
  snprintf(provedores[0], sizeof provedores[0], "Todos");
  provEstado[0] = ADDON_ABA_PRONTO;
  for (int i = 0; i < nAbas && nProvedores < 13; i++) {
    snprintf(provedores[nProvedores], sizeof provedores[nProvedores], "%s", abas[i].nome);
    snprintf(provChaves[nProvedores], sizeof provChaves[nProvedores], "%s", abas[i].chave);
    provEstado[nProvedores] = (unsigned char)abas[i].estado;
    nProvedores++;
  }
  if (escolhido[0]) {
    int j;
    for (j = 1; j < nProvedores; j++)
      if (chave[0] ? !strcmp(provChaves[j], chave) :
          (!provChaves[j][0] && !strcmp(provedores[j], escolhido))) break;
    filtro = j < nProvedores ? j : 0;
  }
  if (filtro >= nProvedores) filtro = 0;
  if (destacado[0] || destacadoChave[0]) {
    int j;
    for (j = 1; j < nProvedores; j++)
      if (destacadoChave[0] ? !strcmp(provChaves[j], destacadoChave) :
          (!provChaves[j][0] && !strcmp(provedores[j], destacado))) break;
    abaFoco = j < nProvedores ? j : filtro;
  } else abaFoco = 0;
  pthread_mutex_unlock(&provTrava);
  if (mudouProvedores) atomic_fetch_add(&folhaRevisao, 1);
}
int stream_recarregar_iniciar(const char *id) {
  if (!aberta || canalFolha || !id || !stream_lista_do_alvo(id)) return 0;
  if (p3Reload.phase == NV_P3_RELOAD_IDLE) {
    p3PreferredSaved = preferida >= 0 && preferida < n;
    p3PlayingSaved = atual >= 0 && atual < n;
    if (p3PreferredSaved) p3PreferredSource = lista[preferida];
    if (p3PlayingSaved) p3PlayingSource = lista[atual];
    p3FocusSaved = 0;
    int i = grupo == 1 && foco >= 0 ? filtrado(foco) : -1;
    // Refresh chip lives above the cards; its focus must not erase the last
    // stream focus remembered for this provider.
    if (i < 0) {
      FolhaMemoria *m = memoriaFolhaDaAba(filtro);
      if (m && m->valido && m->indice >= 0 && m->indice < n &&
          memoriaFolhaId(&lista[m->indice]) == m->fonteId) i = m->indice;
    }
    if (i >= 0 && i < n) {
      p3FocusSource = lista[i];
      p3FocusSaved = 1;
    }
    snprintf(p3AddonKey, sizeof p3AddonKey, "%s",
             filtro > 0 && filtro < nProvedores ? provChaves[filtro] : "");
    snprintf(p3AddonName, sizeof p3AddonName, "%s",
             filtro > 0 && filtro < nProvedores ? provedores[filtro] : "");
    p3ScrollSaved = rolagem;
    p3RestorePending = 1;
    folhaReloadTopo = filtro == 0 && grupo == -1;
    if (folhaReloadTopo) {
      p3RestorePending=0; p3FocusSaved=0;
      folhaNavegou=0;
      memoriasAba[0].valido=0;
    }
  }
  // Revoke any pending OK from native/touch/Android *before* starting network.
  escolha = -1; escolhaGeracao = 0;
  atomic_store(&escolhaAndroid, -1);
  pthread_mutex_lock(&verTrava);
  nv_p3_reload_begin(&p3Reload);
  listaGeracao++;
  atomic_fetch_add(&folhaRevisao, 1);
  pthread_mutex_unlock(&verTrava);
  return 1;
}
static void p3CapturarFocoAtual(void) {
  if (!p3RestorePending || !aberta) return;
  if (grupo == 1) {
    int i = filtrado(foco);
    if (i >= 0 && i < n) {
      p3FocusSource = lista[i];
      p3FocusSaved = 1;
      p3ScrollSaved = rolagem;
    }
  }
  snprintf(p3AddonKey,sizeof p3AddonKey,"%s",
           filtro > 0 && filtro < nProvedores ? provChaves[filtro] : "");
  snprintf(p3AddonName,sizeof p3AddonName,"%s",
           filtro > 0 && filtro < nProvedores ? provedores[filtro] : "");
}
static int nFiltrados(void) {
  folhaDados();
  if (filtro == -1) return ondever_n(alvoPedido);
  return folhaBusca[0] ? folhaBuscaContagens[filtro] : folhaContagens[filtro];
}

// A FONTE QUE O AUTOMATICO ESCOLHERIA. E a resposta a "se eu nao escolher
// nada, o que toca?". A ordem e a mesma de stream_primeira_boa: a lembrada vai
// na frente quando existe; senao, a de maior pontuacao. Pedido do dono, 16/09.
// Uma vez por quadro, nunca por linha: stream_automatico percorre a lista.
static int automaticaDaFolha(void) {
  return !ordemDoAddon() && preferida >= 0 && !lista[preferida].foraCache && !automaticaExcluida(preferida) &&
         (canalFolha || (!excedeDecoder(&lista[preferida]) && stream_filtro_permite(&lista[preferida]))) ? preferida : automaticoDaFolhaModo();
}

// A LISTA AGRUPADA POR RESOLUCAO. A ordem da lista (a pontuacao) vale DENTRO
// de cada grupo; os grupos vao do maior para o menor. `ordem[linha]` e o indice
// em lista[] e e o que o OK escolhe — a navegacao anda nesta ordem, nao na da
// lista, senao a seta desceria por uma linha e o realce apareceria em outra.
//
// Base heights include marks. Source/filter changes rebuild the layout;
// the focused and closing rows add animated offsets to cached positions.
//
// CADA RESOLUCAO SE PARTE EM HDR E SDR (dono, 02/10: "alem de 4K como
// categoria, colocar HDR e SDR"). Grupo = resolucao*2 + (SDR ? 1 : 0), entao a
// ordem fica 4K HDR, 4K SDR, 1080p HDR, 1080p SDR... — numa TV HDR, a fonte
// que liga o modo vem antes da que nao liga, dentro da mesma resolucao. HDR e
// qualquer sinal de imagem estendida: Dolby Vision (inclusive o que so chega
// pelo bit do audio combinado), HDR10+, HDR10, HDR e HLG.
#define FOLHA_RES    4
#define FOLHA_GRUPOS (FOLHA_RES * 2)
static const char *const GRUPO_NOME[FOLHA_RES] = { "4K", "1080p", "720p", "Outras" };
static const char *const GRUPO_SUB[FOLHA_RES]  = { "ULTRA HD", "FULL HD", "HD", "" };
static int ehHdr(const Stream *s) {
  return s->dolbyVision ||
         (s->badges & (badges_bit("v-dv") | badges_bit("v-hdr10plus") | badges_bit("v-hdr10") |
                       badges_bit("v-hdr") | badges_bit("v-hlg") | badges_bit("a-atmos-dv") |
                       badges_bit("a-truehd-dv") | badges_bit("a-dd-dv"))) != 0;
}
// CANAL AO VIVO (dono, 03/10): a folha de Fontes de um canal nao trazia
// resolucao nenhuma — o parser de filme le "1080p" de nome de arquivo, e as
// listas M3U/Xtream dizem "UHD", "FHD", "HD", "SD", "H.265", "50fps" no nome do
// canal. So para canal (stream_folha_canal): a altura vem do texto (rotulo,
// descricao) e os selos de resolucao/codec entram no mesmo caminho do filme,
// entao o grupo e os selos saem iguais. Idempotente. Filme nao passa aqui.
void stream_folha_canal(int sim) { canalFolha = sim != 0; }
void stream_canal_enriquecer(Stream *s) {
  static const char *const HEVC[] = { "hevc", "h265", "h.265", "x265", NULL };
  int a, k;
  if (!s) return;
  a = alturaCanal(s);
  if (!s->altura) s->altura = a;
  if (a >= 1800)      s->badges |= badges_bit("r-4k");
  else if (a >= 1000) s->badges |= badges_bit("r-1080");
  else if (a >= 700)  s->badges |= badges_bit("r-720");
  else if (a > 0)     s->badges |= badges_bit("r-sd");
  for (k = 0; HEVC[k]; k++)
    if (nv_res_tem(s->rotulo, HEVC[k]) || nv_res_tem(s->descricao, HEVC[k])) {
      s->badges |= badges_bit("co-x265"); break;
    }
}
static int grupoRes(const Stream *s) {
  int r;
  if (canalFolha) stream_canal_enriquecer((Stream *)s);
  if (s->altura >= 1800 || (s->badges & badges_bit("r-4k"))) r = 0;
  else if (s->altura >= 1000 || (s->badges & badges_bit("r-1080"))) r = 1;
  else if (s->altura >= 700  || (s->badges & badges_bit("r-720"))) r = 2;
  else r = 3;
  return r * 2 + (ehHdr(s) ? 0 : 1);
}
// A resolucao e a faixa de brilho da PROPRIA fileira (#202): a fonte "Melhor
// para esta TV" fica acima de todos os cabecalhos de grupo e nao dizia a
// resolucao, e o dono pediu o rotulo dentro da linha em foco. Sai como texto
// universal ("4K", "1080p", "DV", "HDR10", "SDR"), sem palavra para traduzir.
static void rotuloQualidade(const Stream *s, char *res, size_t nr, char *faixa, size_t nf, int *hdr) {
  static const char *const RES[FOLHA_RES] = { "4K", "1080p", "720p", "SD" };
  uint64_t b = s->badges;
  if (s->altura <= 0 && !(b & (badges_bit("r-4k") | badges_bit("r-1080") | badges_bit("r-720")))) snprintf(res, nr, "?");
  else snprintf(res, nr, "%s", RES[grupoRes(s) / 2]);
  *hdr = ehHdr(s);
  if (s->dolbyVision || (b & (badges_bit("v-dv") | badges_bit("a-atmos-dv") | badges_bit("a-truehd-dv") | badges_bit("a-dd-dv")))) snprintf(faixa, nf, "DV");
  else if (b & badges_bit("v-hdr10plus")) snprintf(faixa, nf, "HDR10+");
  else if (b & badges_bit("v-hdr10")) snprintf(faixa, nf, "HDR10");
  else if (b & badges_bit("v-hlg")) snprintf(faixa, nf, "HLG");
  else if (*hdr) snprintf(faixa, nf, "HDR");
  else snprintf(faixa, nf, "SDR");
}
static int *ordem;
static float *linhaY, *linhaH;
static unsigned char *linhaCabProv;
static int ordemCap, nOrdem;
// Recovery has a one-shot focus request, surviving an initially empty list.
// It never authorizes source selection or changes other sheet openings.
static int p1RecuperacaoFoco;
static float secY[FOLHA_GRUPOS], alturaTotal;
static int secN[FOLHA_GRUPOS];
// A linha em foco abre (abreFoco 0->1) e a que perdeu o foco fecha (abreAnt
// 1->0) ao mesmo tempo: abrir uma e fechar a outra no mesmo quadro empurraria
// a lista inteira de uma vez.



// MODO "DO ADDON" (Ajustes > Texto das fontes; dono, 02/10: "tem que ter a
// opcao de receber pronto o texto que alguns addons mandam"). O titulo e o
// `name` do addon numa linha so, e embaixo a `description` linha a linha, como
// veio — o AIOStreams do dono manda "11.1 GB | 30.1 Mbps |", o grupo, os
// idiomas e o arquivo, cada um numa linha. Glifo que a Inter nao tem (o ⚡ e o
// ⚑ do formatador) cai fora em text.c, sem virar quadrado.
#define FOLHA_ADDON_LINHAS 6
// Fora do foco a linha mostra so as 2 primeiras linhas do addon; a linha em
// foco abre (mola abreFoco) e mostra todas, ate FOLHA_ADDON_LINHAS. Com 5
// linhas em todas as fontes a lista caberia em 3 telas; assim ela continua
// densa e a que se esta lendo abre inteira.
#define FOLHA_ADDON_FECHADA 2
#define FOLHA_ADDON_LD     26.0f
static void linhaLimpa(char *d, size_t tam, const char *ini, size_t n) {
  size_t k = 0;
  while (n && (*ini == ' ' || *ini == '\t')) { ini++; n--; }
  while (n && (ini[n-1] == ' ' || ini[n-1] == '\t' || ini[n-1] == '\r')) n--;
  for (size_t j = 0; j < n && k + 1 < tam; j++) {
    unsigned char c = (unsigned char)ini[j];
    d[k++] = c < 32 ? ' ' : (char)c;
  }
  d[k] = 0;
}
// Emoji do formatador -> icone Lucide (aj_<nome>.png). A TV nao tem emoji
// colorido; o que nao esta aqui sai limpo em nv_limpar_texto (sem quadrado).
// Um emoji pode vir com o seletor de variacao U+FE0F (EF B8 8F) colado.

static const char *descricaoAddon(const Stream *s) {
  // NuvioTV displays description ?: title, but suppresses it when it repeats
  // the display name. Keep the addon's original description intact.
  const char *nome = s->rotulo[0] ? s->rotulo : s->descricao;
  if (!s->descricao[0] || !strcmp(s->descricao, nome)) return "";
  return s->descricao;
}
static void tituloAddon(const Stream *s, char *buf, size_t tam) {
  // NuvioTV precedence: name, then title, then description.
  const char *nome = s->rotulo[0] ? s->rotulo
                   : s->descricao[0] ? s->descricao : s->provedor;
  snprintf(buf, tam, "%s", nome);
}
typedef struct {
  char titulo[512];
#ifdef NV_ANDROID
  int cardHeight, cardWidth;
  Uint32 cardRetryAt;  // Retry async layout submission if the worker was busy.
  Uint32 cardPollAt, cardWaitSince;
#endif
  float tituloH;
  int descLinhas, descMedida;
  float descHFechada, descHCompleta, arquivoH;
} TextoAddon;
static TextoAddon *textoAddon;
static int textoAddonN, textoAddonCap;
static void textoAddonLimpar(void) {
  free(textoAddon); textoAddon = NULL; textoAddonN = textoAddonCap = 0;
}
static void textoAddonPreparar(TextoAddon *t, const Stream *s) {
  // Most rows need only the compact two-line height. Do not measure every
  // addon description while building a large list; measure full wrapping only
  // when that particular row receives focus.
#ifdef NV_ANDROID
  t->cardHeight = t->cardWidth = 0;
  t->cardRetryAt = t->cardPollAt = t->cardWaitSince = 0;
#endif
  t->descHFechada = FOLHA_ADDON_FECHADA * FOLHA_ADDON_LD;
  t->descHCompleta = t->descHFechada;
  t->descLinhas = FOLHA_ADDON_FECHADA;
  t->descMedida = 0; t->arquivoH=0.0f; t->tituloH=34.0f;
  tituloAddon(s, t->titulo, sizeof t->titulo);
}
static void textoAddonMedirCompleto(TextoAddon *t, const Stream *s) {
  if (t->descMedida) return;
  {
    const char *desc = descricaoAddon(s);
    const float largura = FOLHA_W - FOLHA_PAD_E - FOLHA_PAD_D - 2.0f * FOLHA_TXT;
    float h;
    if ((folhaRelogio || folhaIlha()) && !canalFolha) {
      t->tituloH=txt_bloco_longas(TXT_CALLOUT,t->titulo,235,235,235,0,0,
                                  largura,34.0f,0.0f,0);
      if (t->tituloH < 34.0f) t->tituloH=34.0f;
      h=txt_bloco_longas(TXT_PG_FIM,desc,170,170,170,0,0,
                         largura,FOLHA_ADDON_LD,0.0f,0);
    } else {
      h=txt_bloco(TXT_PG_FIM,desc,170,170,170,0,0,
                  largura,FOLHA_ADDON_LD,0.0f,0);
    }
    if(h<t->descHFechada) h=t->descHFechada;
    t->descHCompleta=h;
    t->descLinhas=(int)ceilf(h/FOLHA_ADDON_LD);
    if(s->arquivo[0]&&!strstr(desc,s->arquivo)) {
      t->arquivoH=((folhaRelogio || folhaIlha()) && !canalFolha)
        ? txt_bloco_longas(TXT_PG_FIM,s->arquivo,170,170,170,0,0,
                           largura,FOLHA_ADDON_LD,0.0f,0)
        : txt_bloco(TXT_PG_FIM,s->arquivo,170,170,170,0,0,
                    largura,FOLHA_ADDON_LD,0.0f,0);
      if(t->arquivoH<FOLHA_ADDON_LD)t->arquivoH=FOLHA_ADDON_LD;
    }
    t->descMedida=1;
  }
}
static TextoAddon *textoAddonDa(int i) {
  static TextoAddon reserva;
  if (textoAddonCap < n) {
    TextoAddon *t = realloc(textoAddon, (size_t)n * sizeof *t);
    if (!t) {
      textoAddonPreparar(&reserva, &lista[i]);
      return &reserva;
    }
    textoAddon = t; textoAddonCap = n;
  }
  while (textoAddonN <= i) {
    textoAddonPreparar(&textoAddon[textoAddonN], &lista[textoAddonN]);
    textoAddonN++;
  }
  return &textoAddon[i];
}

// #479: the addon display text and its wrapped line heights are cached per
// source. Appending preserves prepared entries; replacing the list clears them.
// Textures remain in text.c's LRU rather than storing GLuints here.
// O mesmo indicador nas duas apresentacoes, sem depender de emoji na fonte
// da TV. Negativa posterior, P2P e resposta que nao e video nunca sao prontas.
static void legendaProvedor(const Stream *s, char *buf, size_t tam) {
  char origem[160];
  const char *estado = cacheConfirmado(s) ? "Em cache" : s->cacheNegado && !s->foraCache ? "Fora do cache" : NULL;
  if (!s->url[0] && s->infoHash[0] && s->temSemeadores)
    snprintf(origem, sizeof origem, "%d seeds · %s", s->semeadores, s->provedor);
  else snprintf(origem, sizeof origem, "%s", s->provedor);
  if (estado) snprintf(buf, tam, "%s · %s", i18n(estado), origem);
  else snprintf(buf, tam, "%s", origem);
}
static float desenharCache(const Stream *s, float x, float y, float anim) {
  if (!cacheConfirmado(s)) return 0;
  gfx_icone((GfxRect){x,y+4,22,22},"aj_zap",.88f,.78f,.46f,anim);
  return 30;
}

static int temPalavra(const char *s, const char *p) {
  size_t n = strlen(p);
  for (const char *q = s; *q; q++) {
    if (strncasecmp(q, p, n)) continue;
    if (q > s && isalnum((unsigned char)q[-1])) continue;
    if (isalnum((unsigned char)q[n])) continue;
    return 1;
  }
  return 0;
}
static int temNoTexto(const Stream *s, const char *p) {
  return temPalavra(s->rotulo, p) || temPalavra(s->descricao, p) || temPalavra(s->arquivo, p);
}
// Somente os idiomas DECLARADOS na resposta do addon. Nao usa o nome do
// arquivo, as mascaras dos filtros nem as faixas descobertas pelo player.
// ling_nome nomeia a familia; a variante declarada continua visivel aqui.
static int faixaIdiomaInformado(const char *raw, size_t n) {
  static const char *const ausentes[] = {
    "unknown", "und", "undefined", "null", "none", "n/a", "na", "?", NULL
  };
  if (!n) return 0;
  for (int i = 0; ausentes[i]; i++)
    if (strlen(ausentes[i]) == n && !strncasecmp(raw, ausentes[i], n)) return 0;
  return 1;
}
// Os nomes DECLARADOS sao valores completos, nao nomes de faixas do player.
// ling_do_nome procura radicais ("Malayalam" casa com "Malay"), portanto
// aqui so traduzimos nomes inteiros conhecidos; o resto fica como veio.
static const char *faixaIdiomaDoNome(const char *raw) {
  static const struct { const char *nome, *codigo; } nomes[] = {
    { "English", "en" }, { "French", "fr" }, { "German", "de" },
    { "Italian", "it" }, { "Spanish", "es" }, { "Portuguese", "pt" },
    { "Português", "pt" }, { "Portugues", "pt" },
    { "Brazilian Portuguese", "pob" }, { "Portuguese (Brazil)", "pob" },
    { "Portuguese (Brasil)", "pob" }, { "Portuguese (BR)", "pob" },
    { "Português (Brasil)", "pob" }, { "Português (BR)", "pob" },
    { "Portuguese (Portugal)", "pt-PT" }, { "Portuguese (PT)", "pt-PT" },
    { "Português (Portugal)", "pt-PT" },
    { "ptbr", "pob" },
    { "Arabic", "ar" }, { "Bulgarian", "bg" }, { "Catalan", "ca" },
    { "Chinese", "zh" }, { "Croatian", "hr" }, { "Czech", "cs" },
    { "Danish", "da" }, { "Dutch", "nl" }, { "Estonian", "et" },
    { "Finnish", "fi" }, { "Greek", "el" }, { "Hebrew", "he" },
    { "Hindi", "hi" }, { "Hungarian", "hu" }, { "Icelandic", "is" },
    { "Indonesian", "id" }, { "Japanese", "ja" }, { "Korean", "ko" },
    { "Latvian", "lv" }, { "Lithuanian", "lt" }, { "Malay", "ms" },
    { "Norwegian", "no" }, { "Persian", "fa" }, { "Polish", "pl" },
    { "Romanian", "ro" }, { "Russian", "ru" }, { "Serbian", "sr" },
    { "Slovak", "sk" }, { "Slovenian", "sl" }, { "Swedish", "sv" },
    { "Thai", "th" }, { "Turkish", "tr" }, { "Ukrainian", "uk" },
    { "Vietnamese", "vi" }, { "Filipino", "tl" }, { "Tagalog", "tl" },
    { "Castilian", "es" }, { "Español", "es" }, { "Ingles", "en" },
    { "Frances", "fr" }, { "Alemao", "de" }
  };
  // Alias de entrada do addon; comparar sem traduzir os dados recebidos.
  if (!strcasecmp(raw, "Português (PT)")) return "pt-PT";
  for (size_t i = 0; i < sizeof nomes / sizeof *nomes; i++) {
    if (!strcasecmp(raw, nomes[i].nome) || !strcasecmp(raw, ling_nome(nomes[i].codigo)))
      return nomes[i].codigo;
  }
  return NULL;
}
// ISO curto e variantes BCP-47. A familia termina no '-'/'_', nunca no
// meio de um nome ("ptbravo"), e cada subetiqueta precisa estar completa.
static size_t faixaIdiomaEtiqueta(const char *raw, char *codigo, size_t tam) {
  size_t n = strlen(raw), k = 0, parte = 0;
  if (n < 2 || n >= tam) return 0;
  while (k < n && isalpha((unsigned char)raw[k])) k++;
  if (k < 2 || k > 3 || (k < n && raw[k] != '-' && raw[k] != '_')) return 0;
  for (size_t j = k; j < n; j++) {
    if (raw[j] == '-' || raw[j] == '_') {
      if (j > k && !parte) return 0;
      parte = 0;
    } else if (!isalnum((unsigned char)raw[j]) || ++parte > 8) return 0;
  }
  if (k < n && !parte) return 0;
  for (size_t j = 0; j <= n; j++)
    codigo[j] = raw[j] == '_' ? '-' : (char)tolower((unsigned char)raw[j]);
  return k;
}
static int faixaIdiomaNome(const char *raw, char *nome, unsigned tam) {
  char codigo[32], base[32], regiao[32];
  const char *rotulo, *codigoDoNome;
  size_t n = strlen(raw), k;
  if (!tam || !faixaIdiomaInformado(raw, n)) return 0;
  // BCP-47 / ISO curtos. Aceitar '_' como '-' sem perder PT-PT / ES-419.
  k = faixaIdiomaEtiqueta(raw, codigo, sizeof codigo);
  if (k) {
    snprintf(base, sizeof base, "%.*s", (int)k, codigo);
    rotulo = i18n(ling_nome(base));
    if (k < n && codigo[k + 1]) {
      size_t j;
      for (j = 0; codigo[k + 1 + j] && j + 1 < sizeof regiao; j++)
        regiao[j] = (char)toupper((unsigned char)codigo[k + 1 + j]);
      regiao[j] = 0;
      snprintf(nome, tam, "%s (%s)", rotulo, regiao);
    } else {
      // Sinonimos brasileiros reconhecidos pela folha de faixas.
      if (!strcmp(codigo, "pb") || !strcmp(codigo, "br") || !strcmp(codigo, "ptb"))
        rotulo = i18n(ling_nome("pob"));
      snprintf(nome, tam, "%s", rotulo);
    }
    return nome[0] != 0;
  }
  codigoDoNome = faixaIdiomaDoNome(raw);
  if (codigoDoNome) {
    rotulo = i18n(ling_nome(codigoDoNome));
    if (!strcmp(codigoDoNome, "pt-PT")) snprintf(nome, tam, "%s (PT)", rotulo);
    else snprintf(nome, tam, "%s", rotulo);
  } else snprintf(nome, tam, "%s", i18n(raw));  // sem traducao: preserva o informado
  return nome[0] != 0;
}
static int faixaNomeRepetido(const char *listaNomes, const char *nome) {
  size_t n = strlen(nome);
  for (const char *p = listaNomes; *p;) {
    const char *f = strchr(p, ',');
    size_t tam = f ? (size_t)(f - p) : strlen(p);
    if (tam == n && !strncasecmp(p, nome, n)) return 1;
    if (!f) break;
    p = f + 1;
    while (*p == ' ') p++;
  }
  return 0;
}
int stream_faixas_texto(const Stream *s, int legendas, char *saida, unsigned tam) {
  const char *p, *fim;
  size_t usado = 0;
  if (!saida || !tam) return 0;
  saida[0] = 0;
  if (!s) return 0;
  p = legendas ? s->legendaIdiomas : s->audioIdiomas;
  fim = p + strnlen(p, sizeof s->audioIdiomas);
  while (p < fim) {
    const char *f = memchr(p, ',', (size_t)(fim - p)), *ate = f ? f : fim;
    char raw[sizeof s->audioIdiomas], nome[sizeof s->audioIdiomas + 64];
    while (p < ate && isspace((unsigned char)*p)) p++;
    while (ate > p && isspace((unsigned char)ate[-1])) ate--;
    snprintf(raw, sizeof raw, "%.*s", (int)(ate - p), p);
    if (faixaIdiomaNome(raw, nome, sizeof nome) && !faixaNomeRepetido(saida, nome)) {
      size_t q = strlen(nome), separador = usado ? 2 : 0;
      // Somente nomes completos: uma saida curta nunca corta um glifo UTF-8.
      if (usado + separador + q >= tam) break;
      if (separador) { memcpy(saida + usado, ", ", 2); usado += 2; }
      memcpy(saida + usado, nome, q + 1); usado += q;
    }
    p = f ? f + 1 : fim;
  }
  return (int)usado;
}
static int linhasFaixas(const Stream *s) {
  int n = 0;
  if (!s) return 0;
  for (int legendas = 0; legendas < 2; legendas++) {
    const char *p = legendas ? s->legendaIdiomas : s->audioIdiomas;
    const char *fim = p + strnlen(p, sizeof s->audioIdiomas);
    // O parser entrega CSV limpo. Esta verificacao barata tambem tolera
    // fontes sinteticas vazias/desconhecidas, sem traduzir a lista por quadro.
    while (p < fim) {
      const char *f = memchr(p, ',', (size_t)(fim - p)), *ate = f ? f : fim;
      while (p < ate && isspace((unsigned char)*p)) p++;
      while (ate > p && isspace((unsigned char)ate[-1])) ate--;
      if (faixaIdiomaInformado(p, (size_t)(ate - p))) { n++; break; }
      p = f ? f + 1 : fim;
    }
  }
  return n;
}
static float desenharFaixas(const Stream *s, float x, float y, float w, int sel, float a) {
  float altura = 0;
  for (int legendas = 0; legendas < 2; legendas++) {
    char idiomas[4096], linha[4224];
    int c = sel ? 180 : 140;
    if (!stream_faixas_texto(s, legendas, idiomas, sizeof idiomas)) continue;
    snprintf(linha, sizeof linha, "%s: %s", i18n(legendas ? "Legendas" : "Áudio"), idiomas);
    txt_desenhar_alpha(txt_linha_corta(TXT_PG_FIM, linha, c, c, c - 2, 255, w), x, y + altura, a);
    altura += FOLHA_FAIXA_H;
  }
  return altura;
}
static int audioDeclaradoEm(const Stream *s, const char *pref) {
  const char *p = s->audioIdiomas;
  const char *fim = p + strnlen(p, sizeof s->audioIdiomas);
  // A mesma lista que aparece em "Audio:" governa o chip. Legendas nunca
  // entram nesta leitura, e audio declarado prevalece sobre o nome do arquivo.
  while (p < fim) {
    const char *f = memchr(p, ',', (size_t)(fim - p)), *ate = f ? f : fim;
    char raw[sizeof s->audioIdiomas + 1], codigo[32];
    while (p < ate && isspace((unsigned char)*p)) p++;
    while (ate > p && isspace((unsigned char)ate[-1])) ate--;
    size_t len = (size_t)(ate - p);
    memcpy(raw, p, len); raw[len] = 0;
    const char *cod = faixaIdiomaDoNome(raw);
    if (!cod && faixaIdiomaEtiqueta(raw, codigo, sizeof codigo)) cod = codigo;
    if (cod && ling_casa(cod, pref)) return 1;
    p = f ? f + 1 : fim;
  }
  return 0;
}
// O IDIOMA nao tem logo no pacote de selos, entao vai como texto no fim da
// fileira. Os rotulos antigos continuam onde o addon nao informa audio;
// quando informa, nenhum deles contradiz a lista declarada.
static const char *idiomaDa(const Stream *s) {
  int podePt = !s->audioIdiomas[0] || audioDeclaradoEm(s, "pt");
  if (podePt && (temNoTexto(s, "dublado") || temNoTexto(s, "dub"))) return "Dublado";
  if (podePt && temNoTexto(s, "dual")) return "Dual áudio";
  // Uma secao de legendas em portugues nao anuncia audio em portugues.
  if (podePt && (s->audioIdiomas[0] || !s->legendaIdiomas[0]) &&
      (temNoTexto(s, "portuguese") || temNoTexto(s, "português") ||
       temNoTexto(s, "pt-br") || temNoTexto(s, "ptbr"))) return "Dual áudio";
  if (temNoTexto(s, "legendado") || temNoTexto(s, "leg")) return "Legendado";
  return NULL;
}
static int temAudioPreferido(const Stream *s) {
  const char *pref = idiomaFiltroAudio();
  // An explicit "All" (or an unresolved "Original") is not a guessed
  // language. Otherwise require declared audio metadata, never subtitles,
  // filenames or generic "dub/dual" labels whose language is unknown.
  return !pref[0] || audioDeclaradoEm(s, pref);
}
static const char *ajudaFiltroAudio(void) {
  static char ajuda[512];
  const char *pref = idiomaFiltroAudio();
  snprintf(ajuda, sizeof ajuda, i18n(soDub
    ? "Idioma do filtro de áudio: %s. OK tira o filtro."
    : "Idioma do filtro de áudio: %s. OK liga o filtro."),
    pref[0] ? i18n(ling_nome(pref)) : i18n("Todos"));
  return ajuda;
}

// O TITULO DA LINHA, modo "Do Nuvio": o NOME DO CONTEUDO (dono, 02/10: "deixar
// as badges embaixo e o nome mesmo em cima — Silo Season 2 Episode 5; se fosse
// filme so o nome do filme"). Toda a qualidade fica nos logos embaixo. O nome
// vem de app.c (stream_folha_nome, junto de cada abertura da folha); temporada
// e episodio vem do ALVO DA LISTA ("tt...:2:5"), que e de que episodio estas
// fontes sao — e nao do episodio em foco no detalhe, que pode ser outro.
static char nomeFolha[160];
static int itemFolha = -1;
void stream_folha_item(int indice) { itemFolha = indice; }
void stream_folha_nome(const char *nome) {
  snprintf(nomeFolha, sizeof nomeFolha, "%s", nome ? nome : "");
}

static void streamUiContext(StreamUiJson *b) {
  CatItem *item = NULL;
  char titulo[160];
  int indice = itemFolha;
  snprintf(titulo, sizeof titulo, "%s", nomeFolha);
  streamUiJsonRaw(b, "\"title\":"); streamUiJsonString(b, titulo);
  item = malloc(sizeof *item);
  if (item && indice >= 0 && cat_copiar_item(indice, item)) {
    streamUiJsonRaw(b, ",\"backdrop\":"); streamUiJsonString(b, item->backdrop);
    streamUiJsonRaw(b, ",\"poster\":"); streamUiJsonString(b, item->poster);
    streamUiJsonRaw(b, ",\"logo\":"); streamUiJsonString(b, item->logo);
    streamUiJsonRaw(b, ",\"genres\":"); streamUiJsonString(b, item->genero);
    streamUiJsonRaw(b, ",\"meta\":"); streamUiJsonString(b, item->meta);
    streamUiJsonFormat(b, ",\"isEpisode\":%s,\"season\":%d,\"episode\":%d",
                       item->temporada > 0 && item->episodio > 0 ? "true" : "false",
                       item->temporada, item->episodio);
    streamUiJsonRaw(b, ",\"episodeName\":"); streamUiJsonString(b, item->nomeEpisodio);
  } else {
    streamUiJsonRaw(b, ",\"backdrop\":\"\",\"poster\":\"\",\"logo\":\"\","
                      "\"genres\":\"\",\"meta\":\"\",\"isEpisode\":false,"
                      "\"season\":0,\"episode\":0,\"episodeName\":\"\"");
  }
  free(item);
}

void stream_folha_titulo(char *dst, size_t tamanho) {
  if (dst && tamanho) snprintf(dst, tamanho, "%s", nomeFolha);
}
// Duas partes: o NOME (grande) e o EPISODIO ("Temporada 2 Episodio 5"),
// desenhado menor e mais apagado ao lado (dono, 02/10: "pode deixar menor e
// mais delicado"). Filme e canal ficam so com o nome.
static void tituloConteudo(const Stream *s, char *nome, size_t tn, char *ep, size_t te) {
  const char *c1 = strchr(alvoLista, ':'), *c2 = c1 ? strchr(c1 + 1, ':') : NULL;
  ep[0] = 0;
  // Sem nome (canal, ou quem abriu a folha nao disse), o addon: e o que
  // sobra que diz de onde a linha vem.
  snprintf(nome, tn, "%s", nomeFolha[0] ? nomeFolha : s->provedor);
  if (nomeFolha[0] && c1 && c2 && atoi(c1 + 1) > 0 && atoi(c2 + 1) > 0)
    snprintf(ep, te, i18n("Temporada %d Episódio %d"), atoi(c1 + 1), atoi(c2 + 1));
}

// PACOTE DE SELOS ATIVO: os filtros do pacote que casam com a fonte, ordem do
// pacote. Calculado uma vez por fonte (ver Stream.selosPacote); com o pacote
// "Do Nuvio" devolve 0 e a fileira usa a deteccao embutida. Se nenhum filtro
// casa tambem devolve 0: a fileira cai na deteccao embutida em vez de ficar
// vazia.
_Static_assert(SELOS_MAX_CASADOS == sizeof(((Stream *)0)->selosPacote) / sizeof(unsigned short),
               "Stream.selosPacote e SELOS_MAX_CASADOS tem de ter o mesmo tamanho");
// O CALCULO (fio de fundo): os filtros do pacote ativo contra os textos da fonte.
static void selosCalcular(Stream *s) {
  const char *campos[5];
  unsigned ver = selospacote_versao();
  campos[0] = s->arquivo; campos[1] = s->rotulo; campos[2] = s->descricao; campos[3] = s->provedor;
  s->nSelosPacote = (unsigned char)selospacote_casar(campos, 4, s->selosPacote, SELOS_MAX_CASADOS);
  // Fonte de servidor de midia (Plex/Jellyfin) sabe do Dolby Vision pela faixa
  // e nao pelo nome: se o texto nao o disse, entra a palavra e casa de novo.
  if (s->dolbyVision && selospacote_ativo() < 0) {
    int k, tem = 0;
    for (k = 0; k < (int)s->nSelosPacote; k++) {
      const SeloFiltro *f = selospacote_filtro(s->selosPacote[k]);
      if (f && (strstr(f->nome, "DV") || strstr(f->nome, "Dolby Vision"))) tem = 1;
    }
    if (!tem) {
      campos[4] = "Dolby Vision";
      s->nSelosPacote = (unsigned char)selospacote_casar(campos, 5, s->selosPacote, SELOS_MAX_CASADOS);
    }
  }
  s->selosPacoteVer = ver;
}
// FORA DA THREAD PRINCIPAL. Sao centenas de regex por fonte: feito aqui dentro,
// na chegada de cada addon, a pagina do titulo parava ~2 s por resposta (TCL,
// 05/10/2026: "[quadro] upd=1667.5" com 20 fontes, 2052 com 46). O fio leva uma
// COPIA do trecho da lista e devolve so os tres campos, sob verTrava e so se a
// lista ainda e a mesma (listaGeracao; acrescentar nao muda indice). Ate
// chegar, selosPacoteDa devolve 0 e a fileira usa a deteccao embutida.
typedef struct { unsigned ger; int ini, k; Stream v[]; } SelosLote;
static unsigned selosPedVer, selosPedGer;
#ifdef NV_ANDROID
// One small visible-card job at a time. Never spawn an entire addon batch
// just because the detail page has received streams.
static _Atomic int selosWorkerBusy;
#endif
static void *selosFio(void *u) {
  SelosLote *L = u;
  int i;
  for (i = 0; i < L->k; i++) selosCalcular(&L->v[i]);
  pthread_mutex_lock(&verTrava);
  if (L->ger == listaGeracao)
    for (i = 0; i < L->k && L->ini + i < n; i++) {
      Stream *d = &lista[L->ini + i];
      memcpy(d->selosPacote, L->v[i].selosPacote, sizeof d->selosPacote);
      d->nSelosPacote = L->v[i].nSelosPacote;
      d->selosPacoteVer = L->v[i].selosPacoteVer;
    }
  pthread_mutex_unlock(&verTrava);
  free(L);
#ifdef NV_ANDROID
  atomic_store(&selosWorkerBusy,0);
#endif
  return NULL;
}
static void selosAgendar(int ini, int qtd) {
  SelosLote *L;
  pthread_t fio;
  pthread_attr_t at;
  selosPedVer = selospacote_versao(); selosPedGer = listaGeracao;
  if (qtd <= 0 || ini < 0 || ini + qtd > n) return;
  selospacote_colorido(ajustes_selos_coloridos());
  if (selospacote_ativo() == SELOS_LEGACY || (selospacote_ativo() < 0 && !selospacote_embutidos_ok())) return;
  selosPedVer = selospacote_versao();
  #ifdef NV_ANDROID
  if (atomic_exchange(&selosWorkerBusy,1)) return;
  #endif
  L = malloc(sizeof *L + sizeof(Stream) * (size_t)qtd);
  if (!L) {
#ifdef NV_ANDROID
    atomic_store(&selosWorkerBusy,0);
#endif
    return;
  }
  L->ger = listaGeracao; L->ini = ini; L->k = qtd;
  memcpy(L->v, lista + ini, sizeof(Stream) * (size_t)qtd);
  pthread_attr_init(&at);
  pthread_attr_setdetachstate(&at, PTHREAD_CREATE_DETACHED);
  if (pthread_create(&fio, &at, selosFio, L)) {
    free(L);
#ifdef NV_ANDROID
    atomic_store(&selosWorkerBusy,0);
#endif
  }
  pthread_attr_destroy(&at);
}
static int selosPacoteDa(Stream *s) {
  unsigned ver;
  int nSelos = 0, daLista;
  // O modo colorido vale para a lista inteira: ligar/desligar nos Ajustes
  // sobe a versao do pacote e a lista e recalculada (no fio) na proxima olhada.
  selospacote_colorido(ajustes_selos_coloridos());
  if (selospacote_ativo() == SELOS_LEGACY || (selospacote_ativo() < 0 && !selospacote_embutidos_ok())) return 0;
  ver = selospacote_versao();
  // verTrava: episode changed frees lista on the UI thread while this sheet
  // still draws. The pointer check and the walk have to see the same block.
  pthread_mutex_lock(&verTrava);
  daLista = s >= lista && s < lista + n;
  if (daLista && s->selosPacoteVer == ver) nSelos = s->nSelosPacote;
  else if (daLista) {
#ifdef NV_ANDROID
    // Lazy and viewport driven: the first unmatched visible source gets a
    // bounded job. Existing matches remain immediately usable while scrolling.
    int index=(int)(s-lista);
    pthread_mutex_unlock(&verTrava);
    if (aberta) selosAgendar(index,1);
    return 0;
#else
    if (selosPedVer != ver || selosPedGer != listaGeracao) {
      pthread_mutex_unlock(&verTrava);
      selosAgendar(0,n);
      return 0;
    }
#endif
  } else if (!daLista) {
    int j;
    for (j = 0; j < n; j++)
      if (lista[j].selosPacoteVer == ver && !strcmp(lista[j].url, s->url) && !strcmp(lista[j].rotulo, s->rotulo)) {
        memcpy(s->selosPacote, lista[j].selosPacote, sizeof s->selosPacote);
        s->nSelosPacote = lista[j].nSelosPacote; s->selosPacoteVer = ver;
        nSelos = s->nSelosPacote;
        break;
      }
  }
  pthread_mutex_unlock(&verTrava);
  return nSelos;
}

// Quantos selos do pacote a FILEIRA desenha: com os pacotes embutidos a
// resolucao e o grupo da folha e nao entra nela (como em logosDa), e uma fonte
// so com a resolucao cai na linha de descricao como sempre caiu.
static int selosPacoteVisiveis(Stream *s) {
  int k, n = 0;
  if (!selosPacoteDa(s)) return 0;
  for (k = 0; k < (int)s->nSelosPacote; k++) {
    const SeloFiltro *f = selospacote_filtro(s->selosPacote[k]);
    if (f && !(f->arte != SELO_ARTE_PACOTE && f->resolucao)) n++;
  }
  return n;
}

// A fileira mostra TODOS os logos, inclusive o que tambem esta no titulo
// (dono, 02/10: "tem que colocar as badges do dolby vision tb" — o titulo e
// para ler, o logo e a marca que o olho reconhece de longe). Sai so a
// resolucao, que ja e o grupo.
//
// Os logos de audio COMBINADOS ("Dolby Atmos · Vision", "TrueHD · Vision",
// "Digital · Vision") trazem o Vision dentro, e badges_detectar NAO poe v-dv
// quando ha um deles. Numa fonte Dolby Vision a fileira mostra entao o logo
// do Vision sozinho e o audio sem o Vision, em vez de dizer Vision duas vezes.
static uint64_t logosDa(const Stream *s, uint64_t tira) {
  static const char *const COMB[][2] = {
    { "a-atmos-dv", "a-atmos" }, { "a-truehd-dv", "a-truehd" }, { "a-dd-dv", "a-ddp" },
  };
  uint64_t m = s->badges & ~(badges_bit("r-4k") | badges_bit("r-1080") | badges_bit("r-720") | badges_bit("r-sd"));
  (void)tira;
  if (s->dolbyVision || (m & (badges_bit("v-dv") | badges_bit("a-atmos-dv") |
                              badges_bit("a-truehd-dv") | badges_bit("a-dd-dv")))) {
    m |= badges_bit("v-dv");
    for (size_t k = 0; k < sizeof COMB / sizeof COMB[0]; k++)
      if (m & badges_bit(COMB[k][0])) m = (m & ~badges_bit(COMB[k][0])) | badges_bit(COMB[k][1]);
  }
  return m;
}
// A linha de arquivo existe quando ha arquivo, ou quando a descricao NAO foi
// usada no lugar da fileira de logos (linha sem selo e sem MP4). A altura da
// linha e o desenho perguntam aqui, senao a linha abre um vao vazio.
//
// Da descricao vale so a ULTIMA linha: formatadores como o AIOStreams poem
// tamanho e taxa em cima e o nome do arquivo no fim, e a linha inteira
// repetia os numeros que a coluna da direita ja mostra. Buffer estatico: so
// o fio principal chama, e cada chamador usa o texto antes da seguinte.
static const char *arquivoDa(const Stream *s) {
  static char ult[512];
  const char *p, *f;
  if (s->arquivo[0]) return s->arquivo;
  if (!logosDa(s, 0) && !selosPacoteVisiveis((Stream *)s) && strcmp(containerDa(s), "MP4") && !idiomaDa(s)) return "";
  ult[0] = 0;
  for (p = s->descricao; *p; p = f + 1) {
    f = strchr(p, '\n');
    char l[512];
    linhaLimpa(l, sizeof l, p, f ? (size_t)(f - p) : strlen(p));
    if (l[0]) snprintf(ult, sizeof ult, "%s", l);
    if (!f) break;
  }
  return ult;
}

// A linha de marca e so para o que esta tocando e para a escolha anterior.
// A fonte que o automatico tocaria ganha o selo "Melhor para esta TV" ao
// lado do titulo (melhorDaFolha), e nao mais uma linha "Escolha automatica".
static float alturaArquivoDa(const Stream *s) {
  const char *arquivo = arquivoDa(s);
  float h;
  if (!arquivo[0]) return 0.0f;
  h = txt_bloco(TXT_PG_FIM, arquivo, 125, 125, 123, 0, 0,
                FOLHA_W - FOLHA_PAD_E - FOLHA_PAD_D - 2.0f * FOLHA_TXT, 28.0f, 0, 0);
  return h > FOLHA_ARQ_H ? h : FOLHA_ARQ_H;
}
#ifdef NV_ANDROID
#include "stream_card_android.inc"
#include "stream_scroll_clock.h"
static float cardChromeHeight(void) {
  // Top and bottom 16dp, plus the top badge row and spacing.
  return 2 * FOLHA_TXT + FOLHA_SELO_NUVIO_H + 8.0f;
}
#endif
static int melhorFolha = -1;   // stream_automatico() do quadro, posto antes de montar()
static int temMarca(int i, int automatica) {
  (void)automatica;
  // StreamFit (F03): a measured-heavy source carries its reason on the mark line.
  return i >= 0 && (i == atual || i == preferida || (i == melhorFolha && nFiltrados() > 1) ||
                    fitPesada(i) || lista[i].foraCache || (!canalFolha && stream_vod_falhou_ha(i) >= 0));
}
// Altura de uma linha: base, marca, e o nome do arquivo que abre por mola na
// linha em foco. Usa nOrdem como o indice que a linha vai receber.
static float alturaLinha(int i, int automatica, float abertura, int cabProv) {
  float provH = cabProv ? FOLHA_PROV_H : 0.0f;
  // The new Dynamic Clock renderer sizes cards from the addon's real text.
  if ((folhaRelogio || folhaIlha()) && !canalFolha) {
    // Unlike Legacy's expandable rows, every stream displays the full addon text.
    TextoAddon *t = textoAddonDa(i);
#ifdef NV_ANDROID
    if (lista[i].display.length && t->cardHeight >= 0)
      return provH + cardChromeHeight() + (t->cardHeight ? t->cardHeight : 150.0f);
    if (!lista[i].display.length && !t->descMedida)
      return provH + 14.0f + FOLHA_SELO_NUVIO_H + 8.0f + 34.0f + 84.0f + 14.0f;
#endif
    textoAddonMedirCompleto(t, &lista[i]);
    const char *desc = descricaoAddon(&lista[i]);
    float descH = desc[0] ? t->descHCompleta : 0.0f;
    // Official NuvioTV renders the addon's display name and description,
    // not a separate legacy file-name row. Filenames already formatted into
    // the description stay in place and wrap using txt_bloco_longas().
    return provH + 14.0f + FOLHA_SELO_NUVIO_H + 8.0f + t->tituloH +
           descH + 14.0f;
  }
  float h = FOLHA_LINHA_H + provH + (temMarca(i, automatica) ? FOLHA_MARCA_H : 0);
  if (ajustes_fonte_texto_addon()) {
    TextoAddon *t = textoAddonDa(i);
    if (abertura > 0.001f) textoAddonMedirCompleto(t, &lista[i]);
    float vis = t->descHFechada + (t->descHCompleta - t->descHFechada) * abertura;
    h = provH + 20 + 40 + vis + 18 + (temMarca(i, automatica) ? FOLHA_MARCA_H : 0);
    if (abertura > 0.001f) h += (alturaArquivoDa(&lista[i]) + 8.0f) * abertura;
    if (h < provH + 96.0f) h = provH + 96.0f;
  } else {
    // Full filenames wrap naturally; the focused row grows to fit every line.
    float extra = (abertura > 0.001f ? alturaArquivoDa(&lista[i]) : 0.0f) +
                  FOLHA_FIT_H * fitLinhas(i);
    h += extra * abertura;
  }
  return h + linhasFaixas(&lista[i]) * FOLHA_FAIXA_H;
}
static void porLinha(int i, float *y, int automatica) {
  float abertura = grupo == 1 && nOrdem == foco ? abreFoco : nOrdem == linhaAnt ? abreAnt : 0;
  int anterior = nOrdem > 0 ? ordem[nOrdem - 1] : -1;
  // Provider headings follow addon identity, not just the visible label:
  // two configured add-ons may share the same provider name.
  int cabProv = lista[i].provedor[0] &&
      (anterior < 0 || !mesmoAddon(&lista[anterior], &lista[i]));
  float h = alturaLinha(i, automatica, abertura, cabProv);
  linhaCabProv[nOrdem] = (unsigned char)cabProv;
  ordem[nOrdem] = i;
  linhaY[nOrdem] = *y;
  linhaH[nOrdem] = h;
  *y += h + ((folhaRelogio || folhaIlha()) && !canalFolha ? 32.0f : FOLHA_LINHA_GAP);
  nOrdem++;
}
// Tamanho para ordenar: desconhecido (0) vai para o fim do grupo.
static long tamanhoOrdem(int i) { return lista[i].tamanhoMB > 0 ? lista[i].tamanhoMB : -1; }

// POR QUALIDADE (dono, 02/10): a fonte "Melhor para esta TV" e a PRIMEIRA linha,
// sozinha e sem cabecalho — o selo dela ja diz o que ela e —, e cada grupo
// vem do MAIOR arquivo para o menor. Tamanho e o que mais separa duas fontes
// do mesmo grupo de qualidade (Remux de 60 GB contra encode de 4 GB).
// "Do addon" (#400) preserva ORD sem aplicar esta organizacao.
static int *grupoTmp;
static int *grupoFitTmp;
static int grupoTmpCap;
static float dicaTorrentsAltura;
static float medirDicaTorrents(void) {
  char texto[1536];
  dicaTorrentsAltura = 0;
  if (filtro != -1 && nFiltrados() && dicaTorrents(texto, sizeof texto))
    dicaTorrentsAltura = 12 + txt_bloco(TXT_PG_FIM, texto, 110,110,108,0,0,
      FOLHA_W-FOLHA_PAD_E-FOLHA_PAD_D-2*FOLHA_TXT,28,0,0);
  return dicaTorrentsAltura;
}
static void montarBase(int automatica) {
  float y = 0;
  int g, i, k, m = -1, nt;
  int needed = filtro == -1 ? ondever_n(alvoPedido) : n;
  int saved = !canalFolha && ajustes_fonte_manual() && preferida >= 0 && preferida < n &&
              passaFiltro(preferida) ? preferida : -1;
  if (ordemCap < needed) {
    int cap = needed + 32;
    int *o = realloc(ordem, cap * sizeof *o);
    if (o) ordem = o;
    float *a = realloc(linhaY, cap * sizeof *a);
    if (a) linhaY = a;
    float *b = realloc(linhaH, cap * sizeof *b);
    if (b) linhaH = b;
    unsigned char *p = realloc(linhaCabProv, cap * sizeof *p);
    if (p) linhaCabProv = p;
    if (!o || !a || !b || !p) { nOrdem = 0; return; }
    ordemCap = cap;
  }
  if (filtro == -1) {
    memset(secN, 0, sizeof secN);
    nOrdem = needed;
    for (k = 0; k < needed; k++) {
      ordem[k] = -2-k; linhaCabProv[k] = 0; linhaY[k] = y; linhaH[k] = FOLHA_LINHA_H;
      y += linhaH[k] + FOLHA_LINHA_GAP;
    }
    alturaTotal = y;
    return;
  }
  // #400/#402: ordem do addon, com negativas de cache conhecidas no fim.
  // Rebuilt only when the source data or settings change.
  {
    // Official Nuvio TV groups results by provider, not by resolution/HDR.
    // Preserve add-on response order and keep cached and uncached results
    // together inside their provider instead of splitting the same add-on.
    fitAtualizar();
    memset(secN, 0, sizeof secN);
    nOrdem = 0;
    for (k = 0; k < n; k++) {
      i = ORD(k);
      if (!passaFiltro(i)) continue;
      if (canalFolha) stream_canal_enriquecer(&lista[i]);
      porLinha(i, &y, automatica);
    }
    alturaTotal = y + medirDicaTorrents();
    return;
  }
  if (grupoTmpCap < n) {
    int *t = realloc(grupoTmp, (n + 32) * sizeof *t);
    int *f = realloc(grupoFitTmp, (n + 32) * sizeof *f);
    if (t) grupoTmp = t;
    if (f) grupoFitTmp = f;
    if (!t || !f) { nOrdem = 0; return; }
    grupoTmpCap = n + 32;
  }
  fitAtualizar();
  nOrdem = 0;
  if (saved >= 0) {
    m = saved;
    porLinha(m, &y, automatica);
    y += FOLHA_SEC_GAP - FOLHA_LINHA_GAP;
  } else if (melhorFolha >= 0 && melhorFolha < n && !lista[melhorFolha].foraCache && passaFiltro(melhorFolha) && nFiltrados() > 1 &&
      (melhorFolha >= fitN || fitClasses[melhorFolha] != SF_PESADA)) {
    m = melhorFolha;
    porLinha(m, &y, automatica);
    y += FOLHA_SEC_GAP - FOLHA_LINHA_GAP;
  }
  for (g = 0; g < FOLHA_GRUPOS; g++) {
    secN[g] = 0;
    nt = 0;
    // Na ordem dos addons (ORD), nao na de chegada: a lista enche addon a
    // addon (#221) e o empate de tamanho fica com a ordem do addon.
    for (k = 0; k < n; k++) {
      i = ORD(k);
      if (i != m && !lista[i].foraCache && passaFiltro(i) && grupoRes(&lista[i]) == g) grupoTmp[nt++] = i;
    }
    // Insercao estavel: em tamanho igual vale a ordem do addon.
    for (k = 1; k < nt; k++) {
      int v = grupoTmp[k], j = k - 1;
      while (j >= 0 && tamanhoOrdem(grupoTmp[j]) < tamanhoOrdem(v)) { grupoTmp[j + 1] = grupoTmp[j]; j--; }
      grupoTmp[j + 1] = v;
    }
    // Preserve the approved quality groups and descending-size base order.
    // Only measured-heavy sources move back within their own group.
    streamfit_particionar(grupoTmp, nt, fitClasses, fitN, grupoFitTmp);
    // #205 (sobre o #402): "fora do cache" no fim DO PROPRIO grupo, em vez de
    // despejadas depois de todos os grupos sem cabecalho nenhum em cima — a
    // secao do grupo as abriga, na ordem do addon.
    for (k = 0; k < n; k++) {
      i = ORD(k);
      if (i != m && lista[i].foraCache && passaFiltro(i) && grupoRes(&lista[i]) == g) grupoTmp[nt++] = i;
    }
    if (!nt) continue;
    if (nOrdem) y += FOLHA_SEC_GAP;
    secY[g] = y;
    y += FOLHA_SEC_H;
    secN[g] = nt;
    for (k = 0; k < nt; k++) porLinha(grupoTmp[k], &y, automatica);
  }
  alturaTotal = y + medirDicaTorrents();
}
// Fixed-size settings snapshot: checking it never walks the source list.
static unsigned folhaDadosVersao;
static void folhaDados(void) {
  static int busy, valid;
  static struct FolhaChave {
    unsigned revisao, regras, mortas, abas;
    int valores[30];
    char audio[96], qualidade[32], busca[TECLADO_MAX + 1];
    FonteFalhaConfig falhas;
    int decoder[8];
  } anterior;
  if (busy) return;
  struct FolhaChave key = {0};
  key.revisao = atomic_load(&folhaRevisao);
  key.regras = fonteregra_versao();
  key.mortas = fontesmortas_versao();
  // Addon/plugin que terminou sem fontes ou falhou nao publica Chegada:
  // sem esta chave a aba dele ficava "…"/"Buscando…" para sempre.
  key.abas = addons_parcial_rev();
  memcpy(key.decoder, decoder4k, sizeof decoder4k);
  memcpy(key.decoder + 4, decoderFalhaAltura, sizeof decoderFalhaAltura);
  int v[] = {n, (int)listaGeracao, filtro, soMp4, soCache, soDub, atual, preferida,
    canalFolha, pedidoVod, ajustes_fonte_texto_addon(), ajustes_fonte_ordem_addon(),
    ajustes_fonte_prioridade(), ajustes_fonte_primeira(), ajustes_fonte_hdr(),
    ajustes_fonte_idioma_audio(), ajustes_fonte_manual(), ajustes_fonte_escopo(),
    ajustes_fonte_regex_modo(), ajustes_fonte_usar_outros(), ajustes_fonte_ordem_uso(),
    ajustes_dolby_vision(), ajustes_dv_mkv(), ajustes_dolby_atmos(),
    ajustes_tamanho_min_gb(), ajustes_tamanho_max_gb(), ajustes_idioma(),
    ondever_n(alvoPedido), fitN, folhaRelogio};
  memcpy(key.valores, v, sizeof v);
  snprintf(key.audio, sizeof key.audio, "%s", idiomaFiltroAudio());
  snprintf(key.qualidade, sizeof key.qualidade, "%s", ajustes_qualidade());
  snprintf(key.busca, sizeof key.busca, "%s", folhaBusca);
  fontefalha_config(&key.falhas);
  if (valid && !memcmp(&key, &anterior, sizeof key)) return;
  busy = 1;
  atualizarProvedores();
  memset(folhaContagens, 0, sizeof folhaContagens);
  memset(folhaBuscaContagens, 0, sizeof folhaBuscaContagens);
  folhaOcultos = 0;
  for (int i = 0; i < n; i++) {
    if (passaChips(i)) {
      folhaContagens[0]++;
      if (passaBusca(i)) {
        folhaBuscaContagens[0]++;
        for (int p = 1; p < nProvedores; p++)
          if (doProvedor(&lista[i], p)) { folhaBuscaContagens[p]++; break; }
      }
      for (int p = 1; p < nProvedores; p++)
        if (doProvedor(&lista[i], p)) { folhaContagens[p]++; break; }
    } else if ((canalFolha || stream_filtro_permite(&lista[i])) && !chipsOk(i) &&
        (filtro <= 0 || filtro >= nProvedores || doProvedor(&lista[i], filtro))) folhaOcultos++;
  }
  folhaBloqueada = stream_filtro_bloqueou();
  folhaVisiveis = filtrosVisiveisCalcular();
  folhaAuto = automaticoDaFolhaModoCalcular();
  key.valores[2] = filtro; // Provider arrivals can move the selected tab.
  anterior = key; valid = 1; folhaDadosVersao++;
  busy = 0;
}

// Closed-row prefix positions stay fixed. Only the focused and closing rows
// contribute animated offsets; no prefix array is rewritten during motion.
static float expansaoFoco, expansaoAnt;
static float linhaAltura(int row) {
  return linhaH[row] + (grupo == 1 && row == foco ? expansaoFoco : row == linhaAnt ? expansaoAnt : 0);
}
static float linhaTopo(int row) {
  return linhaY[row] + (grupo == 1 && foco < row ? expansaoFoco : 0) +
         (linhaAnt >= 0 && linhaAnt < row && !(grupo == 1 && linhaAnt == foco) ? expansaoAnt : 0);
}
static float secTopo(int g) {
  return secY[g] + (grupo == 1 && foco < nOrdem && linhaY[foco] < secY[g] ? expansaoFoco : 0) +
    (linhaAnt >= 0 && linhaAnt < nOrdem && linhaY[linhaAnt] < secY[g] &&
      !(grupo == 1 && linhaAnt == foco) ? expansaoAnt : 0);
}
static int primeiraVisivel(float y) {
  int lo = 0, hi = nOrdem;
  while (lo < hi) {
    int mid = lo + (hi-lo)/2;
    if (linhaTopo(mid) + linhaAltura(mid) < y) lo = mid+1;
    else hi = mid;
  }
  return lo;
}
static float expansaoLinha(int row, float abertura, int automatica) {
  if (row < 0 || row >= nOrdem || ordem[row] < 0) return 0;
  return alturaLinha(ordem[row], automatica, abertura, linhaCabProv ? linhaCabProv[row] : 0) - linhaH[row];
}
static float folhaAlturaBase;
static void montar(int automatica) {
  static unsigned versao;
  folhaDados();
  if (versao != folhaDadosVersao) {
    int oldGrupo = grupo, oldAnt = linhaAnt;
    grupo = 0; linhaAnt = -1;
    melhorFolha = folhaAuto;
    montarBase(automatica);
    grupo = oldGrupo; linhaAnt = oldAnt;
    folhaAlturaBase = alturaTotal;
    versao = folhaDadosVersao;
  }
#ifdef NV_ANDROID
  if ((folhaRelogio || folhaIlha()) && !canalFolha && filtro >= 0) {
    expansaoFoco = expansaoAnt = 0;
    alturaTotal = folhaAlturaBase;
    return;
  }
#endif
  expansaoFoco = grupo == 1 ? expansaoLinha(foco, abreFoco, automatica) : 0;
  expansaoAnt = linhaAnt != (grupo == 1 ? foco : -1) ? expansaoLinha(linhaAnt, abreAnt, automatica) : 0;
  alturaTotal = folhaAlturaBase + expansaoFoco + expansaoAnt;
}
#ifdef NV_ANDROID
static void refinarCartoes(int automatica) {
  if ((folhaRelogio || folhaIlha()) && !canalFolha && filtro >= 0) {
    // Refine only the viewport and a small overscan. Once a row is measured
    // its real height survives tab/search changes and no JNI call is needed.
    const int width = (int)(FOLHA_W - FOLHA_PAD_E - FOLHA_PAD_D - 2 * FOLHA_TXT);
    // Keep the visible content anchored as asynchronous measurements arrive.
    // Changing a preceding estimated height must not move the on-screen row.
    int anchor=primeiraVisivel(rolagem);
    if (grupo==1 && foco>=0 && foco<nOrdem &&
        linhaTopo(foco)+linhaAltura(foco)>rolagem &&
        linhaTopo(foco)<rolagem+folhaBase-FOLHA_TOPO) anchor=foco;
    float oldAnchor=anchor<nOrdem?linhaY[anchor]:0.0f;
    float delta = 0;
    int row = primeiraVisivel(rolagem - 320);
    for (; row < nOrdem && linhaY[row] + delta < rolagem + fmaxf(0.0f, folhaBase - FOLHA_TOPO) + 420; ++row) {
      linhaY[row] += delta;
      int i = ordem[row];
      if (i < 0 || width <= 0) continue;
      TextoAddon *t = textoAddonDa(i);
      if (!lista[i].display.length) {
        float old = linhaH[row];
        textoAddonMedirCompleto(t,&lista[i]);
        float h=alturaLinha(i,automatica,0,linhaCabProv[row]);
        delta+=h-old; linhaH[row]=h;
        continue;
      }
      if (t->cardWidth == width && t->cardHeight > 0) continue;
      Uint32 now = SDL_GetTicks();
      if (t->cardWidth != width) {
        t->cardWidth = width;
        t->cardHeight = 0;
        t->cardRetryAt = t->cardPollAt = t->cardWaitSince = 0;
      }
      if (t->cardPollAt && !SDL_TICKS_PASSED(now,t->cardPollAt)) continue;
      t->cardPollAt=now+50u;
      // Polling a queued layout is cheap: no bitmap, JSON or font shaping.
      // Request a new payload only occasionally (e.g. a queue overflow).
      int retry = !t->cardRetryAt || SDL_TICKS_PASSED(now, t->cardRetryAt);
      int height = cardMeasure(i, width, retry);
      if (retry) t->cardRetryAt = now + 750u;
      if (height <= 0) continue;
      t->cardHeight = height;
      float h = alturaLinha(i, automatica, 0, linhaCabProv[row]);
      delta += h - linhaH[row];
      linhaH[row] = h;
    }
    if (delta) {
      for (; row < nOrdem; ++row) linhaY[row] += delta;
      folhaAlturaBase += delta;
    }
    if (anchor<nOrdem && focoFixo<0)
      rolagem=fmaxf(0.0f,rolagem+linhaY[anchor]-oldAnchor);
    alturaTotal = folhaAlturaBase;
  }
}
#endif

static int filtrado(int linha) {
  return linha >= 0 && linha < nOrdem ? ordem[linha] : -1;
}
static int linhaDe(int indice) {
  for (int r = 0; r < nOrdem; r++) if (ordem[r] == indice) return r;
  return -1;
}
// A compact source fingerprint survives list-index changes within a session.
static uint64_t memoriaFolhaTexto(uint64_t h, const char *texto) {
  for (const unsigned char *p = (const unsigned char *)texto; *p; ++p) {
    h ^= (uint64_t)*p;
    h *= UINT64_C(1099511628211);
  }
  return (h ^ UINT64_C(255)) * UINT64_C(1099511628211);
}
static uint64_t memoriaFolhaId(const Stream *s) {
  uint64_t h = UINT64_C(14695981039346656037);
  char indice[32];
  snprintf(indice, sizeof indice, "%d", s->fileIdx);
  h = memoriaFolhaTexto(h, s->addonChave);
  h = memoriaFolhaTexto(h, s->url);
  h = memoriaFolhaTexto(h, s->infoHash);
  h = memoriaFolhaTexto(h, s->rotulo);
  return memoriaFolhaTexto(h, indice);
}
static FolhaMemoria *memoriaFolhaDaAba(int aba) {
  if (aba == 0) return &memoriasAba[0];
  if (aba <= 0 || aba >= nProvedores) return NULL;
  for (int i = 1; i < 13; i++) {
    FolhaMemoria *m = &memoriasAba[i];
    if (!m->usado) continue;
    if (provChaves[aba][0] ? !strcmp(m->chave, provChaves[aba]) :
        (!m->chave[0] && !strcmp(m->nome, provedores[aba]))) return m;
  }
  for (int i = 1; i < 13; i++) {
    FolhaMemoria *m = &memoriasAba[i];
    if (m->usado) continue;
    m->usado = 1;
    snprintf(m->chave, sizeof m->chave, "%s", provChaves[aba]);
    snprintf(m->nome, sizeof m->nome, "%s", provedores[aba]);
    return m;
  }
  return NULL;
}
static void memoriaFolhaGuardar(void) {
  if ((!folhaRelogio && !folhaIlha()) || canalFolha || grupo != 1) return;
  FolhaMemoria *m = memoriaFolhaDaAba(filtro);
  if (!m) return;
  int indice = filtrado(foco);
  if (indice >= 0 && indice < n) {
    static unsigned lastGen, lastRev;
    static int lastIndex=-1;
    static uint64_t lastId;
    unsigned rev=atomic_load(&folhaRevisao);
    if (lastIndex!=indice || lastGen!=listaGeracao || lastRev!=rev) {
      lastId=memoriaFolhaId(&lista[indice]);
      lastIndex=indice; lastGen=listaGeracao; lastRev=rev;
    }
    m->valido = 1;
    m->indice = indice;
    m->linha = foco;
    m->fonteId = lastId;
  } else m->valido = 0;
  m->offset = rolagem;
}
// The same CDN URL may have renewed. Focus follows P1's exact immutable
// release identity rather than row index, arrival order, or signed URL.
static float areaLista(void);
static int p3MesmoLancamento(const Stream *a, const Stream *b) {
  NvFonteId x = {a->addonChave, a->infoHash, a->fileIdx,
                 a->arquivo, a->rotulo, a->tamanhoBytes, a->bingeGroup};
  NvFonteId y = {b->addonChave, b->infoHash, b->fileIdx,
                 b->arquivo, b->rotulo, b->tamanhoBytes, b->bingeGroup};
  if (nv_fonte_mesma_liberacao(&x, &y)) return 1;
  // A weaker source with no immutable metadata can retain focus ONLY when
  // its original URL remains byte-exact and the addon/label/file still match.
  return a->addonChave[0] && !strcmp(a->addonChave,b->addonChave) &&
         a->url[0] && !strcmp(a->url,b->url) &&
         a->fileIdx == b->fileIdx && !strcmp(a->rotulo,b->rotulo);
}
static void p3RestaurarAposResposta(void) {
  if (p3Reload.phase == NV_P3_RELOAD_RETAINED || !aberta || canalFolha) return;
  // Reload also invalidates the previous preferred/current ARRAY positions.
  // Rebind only when the exact release returns; never imply that a different
  // release now plays merely because it happens to occupy the same row.
  if (p3PreferredSaved || p3PlayingSaved) {
    for (int i = 0; i < n; i++) {
      if (p3PreferredSaved && p3MesmoLancamento(&p3PreferredSource,&lista[i])) {
        preferida = i; p3PreferredSaved = 0;
      }
      if (p3PlayingSaved && p3MesmoLancamento(&p3PlayingSource,&lista[i])) {
        atual = i; p3PlayingSaved = 0;
      }
      if (!p3PreferredSaved && !p3PlayingSaved) break;
    }
    if (p3Reload.phase == NV_P3_RELOAD_IDLE)
      p3PreferredSaved = p3PlayingSaved = 0;
  }
  if (!p3RestorePending) return;
  int prov = 0;
  if (p3AddonKey[0] || p3AddonName[0]) {
    for (int k = 1; k < nProvedores; k++) {
      if (p3AddonKey[0] ? !strcmp(p3AddonKey,provChaves[k]) :
           (!provChaves[k][0] && !strcmp(p3AddonName,provedores[k]))) {
        prov = k; break;
      }
    }
    // More providers may still be loading. Don't incorrectly lock to All.
    if (!prov && p3Reload.phase != NV_P3_RELOAD_IDLE) return;
  }
  if (prov && filtro != prov) {
    filtro = abaFoco = prov;
    montar(automaticaDaFolha());
  }
  if (grupo == 1 && p3FocusSaved) {
    for (int row = 0; row < nOrdem; row++) {
      int i = filtrado(row);
      if (i < 0 || i >= n || !p3MesmoLancamento(&p3FocusSource,&lista[i])) continue;
      foco = focoVisto = row;
      linhaAnt = -1; abreFoco = 1.0f; abreAnt = 0.0f;
      rolagem = fmaxf(0.0f,fminf(p3ScrollSaved,
                  fmaxf(0.0f,alturaTotal-areaLista()+40.0f)));
      velRol = 0.0f;
      p3FocusSaved = p3RestorePending = 0;
      return;
    }
  }
  if (!p3FocusSaved || p3Reload.phase == NV_P3_RELOAD_IDLE) {
    // Empty/failed search or vanished exact release: focus the first valid
    // result without pretending a different addon/release is the old card.
    if (grupo == 1 && nOrdem > 0 && !p3FocusSaved) {
      rolagem = fmaxf(0.0f,fminf(p3ScrollSaved,
                  fmaxf(0.0f,alturaTotal-areaLista()+40.0f)));
      velRol = 0.0f;
    }
    p3FocusSaved = p3RestorePending = 0;
  }
}
static void memoriaFolhaRestaurar(void) {
  FolhaMemoria *m = memoriaFolhaDaAba(filtro);
  int linha = -1;
  montar(automaticaDaFolha());
  if (m && m->valido && m->indice >= 0 && m->indice < n &&
      memoriaFolhaId(&lista[m->indice]) == m->fonteId)
    linha = linhaDe(m->indice);
  if (linha < 0 && m && m->valido) {
    for (int r = 0; r < nOrdem; r++) {
      int i = filtrado(r);
      if (i >= 0 && memoriaFolhaId(&lista[i]) == m->fonteId) { linha = r; break; }
    }
  }
  if (linha < 0) linha = 0;
  foco = linha;
  // A vanished source must not resurrect an invalid offset.
  rolagem = linha > 0 && m ? fmaxf(0.0f, fminf(m->offset,
      fmaxf(0.0f, alturaTotal - areaLista() + 40.0f))) : 0.0f;
  velRol = 0.0f;
  focoFixo = -1;
  linhaAnt = -1; focoVisto = foco; abreFoco = 1.0f; abreAnt = 0.0f;
}
static void memoriaFolhaPrimeiro(void) {
  FolhaMemoria *m = memoriaFolhaDaAba(filtro);
  if (m) { m->valido = 0; m->offset = 0.0f; m->linha = 0; }
  memoriaFolhaRestaurar();
}
static int folhaIlha(void) {
  // Playback hosts the selector in the player island. On the title detail page,
  // folhaRelogio routes the same body through the main Dynamic Clock instead.
  // The old full-screen Compose selector is intentionally no longer launched.
  return player_aberto();
}
// The source panel occupies the full usable height of the Dynamic Clock.
// Keep only the top header and a small bottom safe margin; the list itself
// scrolls inside this full-height body.
static float folhaIlhaH(void) { return folhaBase - FOLHA_ILHA_Y - FOLHA_ILHA_CAB; }
static void folhaGeometria(void) {
  if (folhaRelogio) {
    // Island body (ilha_corpo): its top strip is the clock, the list starts below.
    folhaOY = NV_ILHA_Y + NV_ILHA_H + FOLHA_ILHA_PAD - 74.0f;
    folhaBase = NV_TELA_H - FOLHA_ILHA_BASE - 16.0f;
    // Options start as a compact clock island. Choosing Play manually
    // expands the same island to the full-height stream selection panel.
    if(folhaOpcoesEp)folhaBase=fminf(folhaBase,410.0f);
  } else if (folhaIlha()) {
    folhaOY = FOLHA_ILHA_Y + FOLHA_ILHA_CAB + FOLHA_ILHA_PAD - 74.0f;
    folhaBase = NV_TELA_H - FOLHA_ILHA_BASE - 16.0f;
  } else {
    folhaOY = 0.0f;
    folhaBase = NV_TELA_H - FOLHA_MARGEM - 16.0f;
  }
  const char *dica = fraseDicaChips();
  folhaDica = dica ? 18.0f + txt_bloco(TXT_HERO_META, dica, 255,255,255, 0,0,
      FOLHA_W-FOLHA_PAD_E-FOLHA_PAD_D+4.0f-48.0f, 28.0f, 0, 0) : 0.0f;
}
static float areaLista(void) { return folhaBase - FOLHA_TOPO; }
// A linha em foco no meio da area; a primeira de um grupo leva o cabecalho
// junto, senao subir ate ela deixaria "4K" escondido acima da borda.
static float alvoRolagem(void) {
  float area = areaLista(), alvo, max;
  if (grupo != 1 || foco >= nOrdem) return rolagem;
  alvo = linhaTopo(foco) - (area - linhaAltura(foco)) * .5f;
  for (int g = 0; g < FOLHA_GRUPOS; g++)
    if (secN[g] && secTopo(g) + FOLHA_SEC_H == linhaTopo(foco) && alvo > secTopo(g)) alvo = secTopo(g);
  max = alturaTotal - area + 40.0f;
  if (alvo > max) alvo = max;
  if (alvo < 0) alvo = 0;
  return alvo;
}

// O foco do cabecalho e do seletor de addon segue o botao primario do app:
// fill accent limpo e halo macio atras do alvo. A LINHA nao usa este foco —
// la a superficie clara com contorno fino e o que o mockup aprovado mostra,
// e um bloco cheio de acento de 112 px de altura era justamente o "infantil".
static void focoFonte(GfxRect r, float raio, float alfa) {
  float sr, sg, sb;
  if (alfa <= 0.01f) return;
  ajustes_acento(&sr, &sg, &sb);
  botao_luz(r, 0.55f, alfa);
  gfx_cor(r, raio, sr, sg, sb, alfa);
}

// EQUALIZADOR DO "REPRODUZINDO AGORA". O player nativo nao expoe amplitude
// de audio por quadro, entao isto NAO finge ser medidor: e uma assinatura visual
// discreta de que a fonte esta ativa. `alt` e a altura da caixa: na linha da
// marca as barras tem a altura das letras.
static void desenharAudioBars(float x, float y, float alt, float alfa, Uint32 agora) {
  static const float parado[FOLHA_AUDIO_N] = { .35f, .58f, .82f, .52f, .72f, .44f, .64f, .48f };
  float cr, cg, cb;
  ajustes_acento(&cr, &cg, &cb);
  for (int i = 0; i < FOLHA_AUDIO_N; i++) {
    float nivel = parado[i], h;
    if (!ajustes_animacoes_reduzidas())
      nivel = .22f + .78f * (.5f + .5f * sinf((float)agora * .0042f + i * .82f));
    h = alt * (.25f + .75f * nivel);
    gfx_cor((GfxRect){ x + i * (FOLHA_AUDIO_BAR * .5f + FOLHA_AUDIO_GAP * .6f), y + alt - h,
                       FOLHA_AUDIO_BAR * .5f, h }, .5f, cr, cg, cb, alfa * .92f);
  }
}

void stream_folha_abrir(void) {
  // A reopened sheet must not resurrect the old, display-only reload cards.
  if (p3Reload.phase == NV_P3_RELOAD_RETAINED) stream_recarregar_primeira();
  p3ReloadAbort();
  folhaOpcoesEp=0;
  folhaOpcoesEscolha=-1;
  // A busca nova pode estar na fila enquanto a lista ainda e do episodio
  // anterior. A folha fica vazia ate chegarem fontes do alvo pedido (#513).
  if (alvoPedido[0] && n > 0 && !stream_lista_do_alvo(alvoPedido))
    stream_invalidar("source sheet target changed");
#ifdef NV_TOUCH_UI
  toquerol_limpar(&toqueFontes); toquerol_limpar(&toqueFontesAbas); toqueFontesAbasOffset = 0;
#endif
  int excl, aut;
  fitAbrir();
  aberta=1; escolha=-1; grupo=1; filtro=0; abaFoco=0; filtroVisto=-2; pillW=-1.0f; trocaDesde=0; soMp4=0; soCache=0; soDub=0; recarregar=0;
  memset(memoriasAba, 0, sizeof memoriasAba);
  selosAnimFoco = -1; // A fresh selector opening gets one badge-strip pass.
  folhaNavegou = 0;
  folhaReloadTopo = 0;
  p1RecuperacaoFoco = 0;
  folhaBusca[0] = 0;
  buscaAnim = 0.0f;
  provChipOffset = provChipVel = provChipTarget = 0.0f;
  // The official selector has no legacy quick-filter toolbar.
  soMp4 = soCache = soDub = 0;
  atomic_store(&escolhaAndroid, -1);
  atomic_store(&cancelarAndroid, 0);
  atomic_store(&recarregarAndroid, 0);
  { float ix, iy, iw, ih;
    folhaRelogio = !player_aberto() && ajustes_relogio_ligado() && ilha_rect(&ix, &iy, &iw, &ih); }
  recarregarFonteConfirmacao = 0;
  recarregarFontePerfil = nv_perfil_sessao_ler();
  recarregarFonteContexto = canalFolha ? 0 : player_recarregar_contexto();
  // Segurar OK numa fonte le a lista da conta TorBox: ela ja sai agora.
  if (!canalFolha) partes_aquecer();
  folhaGeometria();
  atualizarProvedores();
  ondever_apps_atualizar();
  // Every new manual selection starts at the first stream rather than
  // jumping to an automatic recommendation further down the list.
  aut = automaticaDaFolha();
  melhorFolha = automaticoDaFolhaModo();
  abreFoco = 1; abreAnt = 0; linhaAnt = -1; foco = 0;
  focoFixo = -1; focoVisto = 0;
  montar(aut);
  rolagem = 0.0f; velRol = 0.0f;
  // A CONTAGEM DA FOLHA NO LOG (#132). O log tinha "[addons] X: N fontes" e
  // "[addons] total N" de um lado e nada do que a folha mostrou do outro: um
  // relato de "so 1 fonte listada" nao tinha como dizer se a queda foi no
  // addon, no descarte de torrent sem debrid ou na folha.
  pthread_mutex_lock(&autoExclTrava);
  excl = nAutomaticasExcluidas;
  pthread_mutex_unlock(&autoExclTrava);
  printf("[fonte] folha: %d de %d na lista (%d addon(s); %d torrent(s) sem debrid "
         "descartado(s); %d ja recusada(s) pelo automatico, continuam na folha)\n",
         nFiltrados(), n, nProvedores - 1, descartadosSemDebrid, excl);
  int conhecidos = 0, pesados = 0, diag = 0, pass = 0;
  for (int i = 0; i < fitN; i++) {
    conhecidos += fitClasses[i] != SF_DESCONHECIDA;
    pesados += fitClasses[i] == SF_PESADA;
  }
  for (int i = 0; i < fitFoto.n; i++) {
    diag += fitFoto.hosts[i].origem == SF_ORIGEM_DIAGNOSTICO;
    pass += fitFoto.hosts[i].origem == SF_ORIGEM_PASSIVA;
  }
  printf("[stream_fit] snapshot hosts=%d diagnostic=%d passive=%d classified=%d heavy=%d runtime=%s\n",
         fitFoto.n, diag, pass, conhecidos, pesados,
         fitFotoOrigem == SF_DUR_MEDIA ? "media" : fitFotoOrigem == SF_DUR_METADATA ? "metadata" : "unknown");
  fflush(stdout);
}
// Q26/Q27: returning from a manually abandoned loading source should show
// the exact previously selected row when it still exists. This is an explicit
// one-shot focus operation, not a new selection, search, reload, or autoplay.
// Ordinary first-play and failed-recovery selector focus remain untouched.
void stream_folha_focar_fonte(int indice) {
  if (!aberta || canalFolha || indice < 0 || indice >= n) return;
  montar(automaticaDaFolha());
  int row = linhaDe(indice);
  if (row < 0) return; // filtered/removed source: keep existing valid focus
  grupo = 1;
  foco = focoVisto = row;
  linhaAnt = -1;
  abreFoco = 1.0f;
  rolagem = fmaxf(0.0f, linhaTopo(row) - NV_TELA_H * .4f);
  velRol = 0.0f;
}
// Q11: only the recovery path requests this. When addons are still loading,
// stream_folha_atualizar() applies the focus when the first usable row arrives.
void stream_folha_focar_primeira_disponivel(void) {
  if (aberta && !canalFolha) p1RecuperacaoFoco = 1;
}
// Present episode actions INSIDE the native Dynamic Clock island, using
// exactly the same expansion and focus owner as the stream selection panel.
void stream_folha_abrir_opcoes_ep(int watched) {
  stream_folha_abrir();
  folhaOpcoesVisto=watched?1:0;
  folhaOpcoesEp=1;
  folhaOpcoesFoco=0;
  folhaOpcoesEscolha=-1;
  folhaGeometria();
}
int stream_folha_opcoes_escolheu(int *escolha) {
  int v=folhaOpcoesEscolha;
  folhaOpcoesEscolha=-1;
  if(v<0)return 0;
  if(escolha)*escolha=v;
  return 1;
}
// True only for the movie/episode stream picker expanding the Dynamic Clock.
// Keep this side-effect-free: ilha.c calls it during rendering.
int stream_folha_relogio_expandido(void) {
  return folhaRelogio && !canalFolha && (aberta || anim > 0.005f);
}
int stream_folha_aberta(void) {
  if (atomic_exchange(&cancelarAndroid, 0)) {
    aberta = 0; escolha = -1;
    atomic_store(&escolhaAndroid, -1);
    atomic_store(&androidSelectorAtivo, 0);
    return 0;
  }
  if (!aberta) atomic_store(&androidSelectorAtivo, 0);
  return aberta;
}
float stream_folha_anim(void) { return anim; }

// A MESMA FONTE entre duas montagens da lista (ver stream_atualizar_lista).
// Url sozinha nao basta: torrent sem debrid resolvido tem url vazia e se
// distingue pelo hash e pelo arquivo.
static int mesmaFonte(const Stream *a, const Stream *b) {
  return a->fileIdx == b->fileIdx && mesmoAddon(a, b) &&
         !strcmp(a->url, b->url) && !strcmp(a->infoHash, b->infoHash) &&
         !strcmp(a->rotulo, b->rotulo);
}
static int acharFonte(const Stream *alvo) {
  for (int i = 0; i < n; i++) if (mesmaFonte(&lista[i], alvo)) return i;
  return -1;
}

// LISTA CRESCENDO COM A FOLHA ABERTA (issue #221). A pessoa pode estar
// descendo a lista quando o addon seguinte responde: o realce fica na MESMA
// fonte, mesmo que ela mude de linha (grupo de resolucao novo acima, ou addon
// anterior na ordem). Com a folha aberta ainda vazia, a primeira leva poe o
// realce na que o automatico tocaria — o mesmo criterio de stream_folha_abrir.
void stream_atualizar_lista(const Stream *l, int qtd) {
  static Stream marca[3];   // ~8 KB cada: fora da pilha
  int tem[3] = {0}, idx[3], g = grupo, f = foco, k;
  idx[0] = atual; idx[1] = preferida;
  idx[2] = aberta && grupo == 1 ? filtrado(foco) : -1;
  for (k = 0; k < 3; k++)
    if (idx[k] >= 0 && idx[k] < n) { marca[k] = lista[idx[k]]; tem[k] = 1; }
  stream_definir_lista(l, qtd);
  if (tem[0]) atual = acharFonte(&marca[0]);
  if (tem[1]) preferida = acharFonte(&marca[1]);
  foco = f;   // fora da lista, `foco` e o botao do cabecalho
  if (aberta && g == 1) {
    int alvo = tem[2] ? acharFonte(&marca[2]) : -1, r;
    atualizarProvedores();
    montar(automaticaDaFolha());
    if (alvo < 0 && !tem[2]) alvo = atual >= 0 ? atual : automaticaDaFolha();
    r = alvo >= 0 ? linhaDe(alvo) : -1;
    if (r >= 0) foco = r;
    // Mudar de linha por causa da lista nao e a pessoa andando: sem isto a
    // linha em foco fecharia e reabriria o nome do arquivo a cada addon.
    focoVisto = foco; linhaAnt = -1;
  }
}
int stream_folha_n(void) { return nFiltrados(); }
// DETALHES DA FONTE (#355): o titulo e a descricao do addon sao cortados na
// linha (uma fileira de selos, duas linhas de texto). O texto inteiro existe
// em Stream.rotulo / descricao / arquivo; esta modal o mostra por completo,
// por cima da folha. Copia no abrir (a lista pode recarregar por baixo) e
// NUNCA toca em Stream.url: la mora a chave do debrid.
static int   detAberto;
static float detAnim, detRol, detRolAlvo, detAlt;   // detAlt: altura do corpo, medida no desenho
static char  detProv[96], detTit[512], detArq[512], detDesc[4096];
static char  detAudio[4096], detLegendas[4096];
#define DET_PASSO 84.0f
static void detalheAbrir(const Stream *s) {
  char tmp[sizeof s->descricao];
  detProv[0]=detTit[0]=detArq[0]=detDesc[0]=0;
  // Sem NV_LIMPA_UMA_LINHA: o \n da descricao fica, txt_bloco quebra nele.
  nv_limpar_texto(s->provedor,detProv,sizeof detProv,NV_LIMPA_UMA_LINHA);
  nv_limpar_texto(s->rotulo,detTit,sizeof detTit,0);
  nv_limpar_texto(s->arquivo,detArq,sizeof detArq,NV_LIMPA_UMA_LINHA);
  snprintf(tmp,sizeof tmp,"%s",s->descricao);
  for(char *p=tmp,*q=tmp;;p++){ if(*p!='\r') *q++=*p; if(!*p) break; }
  nv_limpar_texto(tmp,detDesc,sizeof detDesc,0);
  stream_faixas_texto(s,0,detAudio,sizeof detAudio);
  stream_faixas_texto(s,1,detLegendas,sizeof detLegendas);
  detAberto=1; detRol=detRolAlvo=0; detAlt=0;
}
int  stream_detalhe_aberto(void) { return detAberto; }
const char *stream_detalhe_texto(void) { return detDesc; }
int  stream_detalhe_tecla_abre(const SDL_Event *e) {
  SDL_Keycode k=e->key.keysym.sym;
  return k==SDLK_i || k==SDLK_F5 || (int)e->key.keysym.scancode==NV_SCANCODE_YELLOW
      || (int)e->key.keysym.scancode==NV_SCANCODE_CH_DOWN
#ifdef NV_ANDROID
      || k==SDLK_F9   // o Info do controle Android chega como F9 (NuvioActivity)
#endif
      ;
}
// Devolve 1 se a modal consumiu o evento (sempre, enquanto aberta).
static int detalheEvento(const SDL_Event *e) {
  SDL_Keycode k;
  if(!detAberto) return 0;
  if(e->type!=SDL_KEYDOWN) return 1;
  k=e->key.keysym.sym;
  if(e->key.repeat && stream_detalhe_tecla_abre(e)) return 1;   // o dedo que abriu nao fecha
  if(k==SDLK_ESCAPE||k==SDLK_AC_BACK||k==SDLK_BACKSPACE||k==SDLK_DELETE||
     k==SDLK_RETURN||k==SDLK_KP_ENTER||stream_detalhe_tecla_abre(e)) { detAberto=0; return 1; }
  if(k==SDLK_UP) detRolAlvo-=DET_PASSO;
  else if(k==SDLK_DOWN) detRolAlvo+=DET_PASSO;
  else if(k==SDLK_PAGEUP) detRolAlvo-=DET_PASSO*3;
  else if(k==SDLK_PAGEDOWN) detRolAlvo+=DET_PASSO*3;
  if(detRolAlvo<0) detRolAlvo=0;
  return 1;
}
static void ponteiroDetalhe(int a, int b) { (void)a; (void)b; detAberto = 0; }

// ARQUIVOS DESTA FONTE (partes.h, dono 16/10/2026): SEGURAR OK numa fonte abre
// a lista dos videos do item dela no TorBox; o toque curto continua tocando a
// fonte (no KEYUP, como em toda lista com menu de segurar — ctxlista.h). A
// modal fica por cima da folha, como a de detalhes. Escolher um arquivo fecha
// as duas e deixa o pedido para app.c (stream_partes_escolheu).
static CtxHold folhaHold;
static int   ptAberto, ptFonte = -1, ptFoco, ptFocoPosto;
static Uint32 ptDesde;
static float ptAnim, ptRol, ptRolAlvo;
static PartesLista ptL;
static char  ptProv[96];
static int   ptEscolhaFonte = -1, ptEscolhaK = -1;
static unsigned ptEscolhaGeracao;
static PartesLista ptEscolhaL;
#define PT_LINHA_H 84.0f
#define PT_JAN_H   440.0f
// AS LINHAS DA MODAL (dono, 16/10): "Escolher outra copia" no topo (menos num
// casamento por hash), os arquivos da aba (Episodios com separador por
// temporada / Especiais / Extras), ou a lista de copias do titulo.
enum { PR_ESCOLHER = 0, PR_TEMPORADA, PR_ARQ, PR_COPIA, PR_AIRLOCK };
typedef struct { int tipo, idx; float y, h; } PtLinha;
static PtLinha *ptLinhas;
static int ptCapLinhas;
static int ptNLinhas, ptAba, ptCopias, ptSemCopias;
static int ptAbaTipos[3], ptNAbas;
// AIRLOCK (TorBox): a linha do topo liga/desliga o item da lista. Visivel so
// com a lista pronta e uma conta TorBox que pode usar a API.
static int ptAirOcupado, ptAirItem, ptAirUsenet;
static char ptAirMsg[160];
static int ptAirlockVisivel(void) {
  return ptL.estado == PARTES_PRONTO && ptL.item > 0 && !ptCopias && debrid_tb_disponivel() > 0;
}

static int linhaAceitaPartes(int i) {
  return partes_disponivel() && !canalFolha && i >= 0 && i < n &&
         (!strncmp(lista[i].url, "http", 4) || lista[i].infoHash[0]);
}
static void partesAbrirPainel(int i) {
  ptAberto = 1; ptFonte = i; ptFoco = 0; ptFocoPosto = 0; ptRol = ptRolAlvo = 0; ptDesde = SDL_GetTicks();
  ptAba = 0; ptCopias = 0; ptSemCopias = 0; ptNLinhas = 0;
  ptAirMsg[0] = 0;
  partes_lista_limpar(&ptL);
  ptL.estado = PARTES_BUSCANDO; ptL.atual = -1;
  nv_limpar_texto(lista[i].provedor, ptProv, sizeof ptProv, NV_LIMPA_UMA_LINHA);
  // O que a busca tem para casar, sem URL: o arquivo da fonte, se o link traz
  // um hash, e o titulo para o achado pelo nome.
  { char hs[2][41];
    const char *b = strrchr(lista[i].arquivo, '/');
    int nh = partes_hashes_texto(lista[i].url, hs, 2);
    printf("[partes] hold OK on source #%d (%s): asking TorBox for its files | file=%s | hash: %s | title=%s\n", i,
           lista[i].provedor[0] ? lista[i].provedor : "-", b ? b + 1 : lista[i].arquivo[0] ? lista[i].arquivo : "-",
           lista[i].hashTorrent[0] || lista[i].infoHash[0] ? "from the add-on" : nh ? "in the link" : "none",
           nomeFolha[0] ? nomeFolha : "-");
    fflush(stdout); }
  partes_pedir(&lista[i], nomeFolha);
}
// Current file: multipart session, recorded standalone file, or source file.
// Match TorBox item and transport before file ID; -1 if none.
static int ptTocando(void) {
  const PartesLista *sl = partes_sessao_lista();
  if (ptL.estado != PARTES_PRONTO) return -1;
  if (sl && sl->item == ptL.item && sl->usenet == ptL.usenet && player_aberto()) {
    int k = partes_sessao_indice();
    if (k >= 0 && k < sl->n)
      for (int i = 0; i < ptL.n; i++) if (ptL.arq[i].id == sl->arq[k].id) return i;
  }
  if (player_aberto()) {
    char alvo[NV_STREAM_ID_CAP];
    PartesPonto p;
    if (player_id_canal()[0]) nv_stream_id_copy(alvo,sizeof alvo,player_id_canal());
    else player_id_stream(alvo,sizeof alvo);
    if (partes_arquivo_de(alvo, &p)) {
      if (p.item == ptL.item && p.usenet == ptL.usenet)
        for (int i = 0; i < ptL.n; i++) if (ptL.arq[i].id == p.arquivo) return i;
      return -1;
    }
  }
  return ptFonte == atual && player_aberto() ? ptL.atual : -1;
}
static int ptSelecionavel(int r) { return r >= 0 && r < ptNLinhas && ptLinhas[r].tipo != PR_TEMPORADA; }
static int ptCopiasVisiveis(void) { return ptCopias || ptL.estado == PARTES_ESCOLHER; }
// As abas que existem nesta lista (so as que tem arquivo).
static void ptAbas(void) {
  int tem[3] = {0, 0, 0};
  ptNAbas = 0;
  for (int i = 0; i < ptL.n; i++) if (ptL.arq[i].tipo >= 0 && ptL.arq[i].tipo < 3) tem[ptL.arq[i].tipo] = 1;
  for (int t = 0; t < 3; t++) if (tem[t]) ptAbaTipos[ptNAbas++] = t;
  if (ptAba >= ptNAbas) ptAba = ptNAbas > 0 ? ptNAbas - 1 : 0;
}
// Monta as linhas do que a modal mostra agora.
static void ptMontar(void) {
  float y = 0;
  ptNLinhas = 0;
  int needed = 2 * ptL.n + PARTES_COPIAS + 2;
  if (needed > ptCapLinhas) {
    PtLinha *rows = realloc(ptLinhas, (size_t)needed * sizeof *rows);
    if (!rows) { ptL.estado = PARTES_ERRO; return; }
    ptLinhas = rows; ptCapLinhas = needed;
  }
  if (ptCopiasVisiveis()) {
    for (int c = 0; c < ptL.nCopias; c++) {
      ptLinhas[ptNLinhas] = (PtLinha){PR_COPIA, c, y, PT_LINHA_H}; y += PT_LINHA_H; ptNLinhas++;
    }
    return;
  }
  if (ptL.estado != PARTES_PRONTO || ptL.n <= 0) return;
  ptAbas();
  if (ptAirlockVisivel()) { ptLinhas[ptNLinhas++] = (PtLinha){PR_AIRLOCK, 0, y, 64.0f}; y += 64.0f; }
  if (!ptL.exato) { ptLinhas[ptNLinhas++] = (PtLinha){PR_ESCOLHER, 0, y, 64.0f}; y += 64.0f; }
  { int tipo = ptNAbas ? ptAbaTipos[ptAba] : PARTE_EP, temps = 0, ult = -1, ultT = -999;
    // Separador de temporada so com duas ou mais temporadas nos episodios.
    if (tipo == PARTE_EP)
      for (int i = 0; i < ptL.n; i++)
        if (ptL.arq[i].tipo == PARTE_EP && ptL.arq[i].temporada != ult) { if (ptL.arq[i].temporada > 0) temps++; ult = ptL.arq[i].temporada; }
    for (int i = 0; i < ptL.n; i++) {
      if (ptL.arq[i].tipo != tipo) continue;
      if (temps >= 2 && ptL.arq[i].temporada != ultT) {
        ultT = ptL.arq[i].temporada;
        ptLinhas[ptNLinhas++] = (PtLinha){PR_TEMPORADA, ultT, y, 46.0f}; y += 46.0f;
      }
      ptLinhas[ptNLinhas++] = (PtLinha){PR_ARQ, i, y, PT_LINHA_H}; y += PT_LINHA_H;
    }
  }
}
static int ptLinhaDoArquivo(int k) {
  for (int r = 0; r < ptNLinhas; r++) if (ptLinhas[r].tipo == PR_ARQ && ptLinhas[r].idx == k) return r;
  return -1;
}
static int ptPrimeira(void) { for (int r = 0; r < ptNLinhas; r++) if (ptSelecionavel(r)) return r; return 0; }
static void ptIrAba(int d) {
  if (ptNAbas < 2) return;
  ptAba = (ptAba + d + ptNAbas) % ptNAbas;
  ptMontar();
  ptFoco = 0;
  // Abre no primeiro arquivo da aba (a linha "Escolher outra copia" fica em cima).
  for (int r = 0; r < ptNLinhas; r++) if (ptLinhas[r].tipo == PR_ARQ) { ptFoco = r; break; }
  ptRolAlvo = 0;
}
static int partesEvento(const SDL_Event *e) {
  SDL_Keycode k;
  if (!ptAberto) return 0;
  if (e->type != SDL_KEYDOWN) return 1;
  k = e->key.keysym.sym;
  if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE || k == SDLK_DELETE) {
    // Nas copias abertas pela linha "Escolher outra copia": volta aos arquivos.
    if (ptCopias && ptL.estado == PARTES_PRONTO) {
      ptCopias = 0; ptMontar(); ptFoco = ptPrimeira();
      for (int r = 0; r < ptNLinhas; r++) if (ptLinhas[r].tipo == PR_ESCOLHER) { ptFoco = r; break; }
      ptRolAlvo = 0; return 1;
    }
    if (ptSemCopias) { ptSemCopias = 0; return 1; }
    ptAberto = 0; partes_cancelar(); return 1;
  }
  // O OK segurado que abriu a modal continua repetindo: nao e escolha.
  if (e->key.repeat && (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE)) return 1;
  if (ptNLinhas <= 0) {
    if (k == SDLK_RETURN || k == SDLK_KP_ENTER) { if (ptSemCopias) ptSemCopias = 0; else ptAberto = 0; }
    return 1;
  }
  if (k == SDLK_UP) { int r = ptFoco - 1; while (r >= 0 && !ptSelecionavel(r)) r--; if (r >= 0) ptFoco = r; }
  else if (k == SDLK_DOWN) { int r = ptFoco + 1; while (r < ptNLinhas && !ptSelecionavel(r)) r++; if (r < ptNLinhas) ptFoco = r; }
  else if (k == SDLK_LEFT && !ptCopiasVisiveis()) ptIrAba(-1);
  else if (k == SDLK_RIGHT && !ptCopiasVisiveis()) ptIrAba(1);
  else if ((k == SDLK_RETURN || k == SDLK_KP_ENTER) && ptSelecionavel(ptFoco)) {
    const PtLinha *ln = &ptLinhas[ptFoco];
    if (ln->tipo == PR_AIRLOCK) {
      if (!ptAirOcupado) {
        ptAirOcupado = 1; ptAirMsg[0] = 0; ptAirItem = ptL.item; ptAirUsenet = ptL.usenet;
        partes_airlock_pedir(ptL.usenet, ptL.item, !ptL.airlock);
      }
    } else if (ln->tipo == PR_ESCOLHER) {
      if (ptL.nCopias <= 0) { ptSemCopias = 1; return 1; }
      ptCopias = 1; ptMontar(); ptFoco = 0; ptRolAlvo = 0;
      for (int c = 0; c < ptL.nCopias; c++) if (ptL.copias[c].item == ptL.item) { ptFoco = c; break; }
      printf("[partes] Choose another copy: %d cop%s listed\n", ptL.nCopias, ptL.nCopias == 1 ? "y" : "ies");
      fflush(stdout);
    } else if (ln->tipo == PR_COPIA) {
      const ParteCopia *c = &ptL.copias[ln->idx];
      if (ptFonte >= 0 && ptFonte < n) {
        printf("[partes] copy %d picked (%d pts): TorBox torrent %d\n", ln->idx + 1, c->pontos, c->item);
        fflush(stdout);
        partes_pedir_item(&lista[ptFonte], c->item);
        ptAirMsg[0] = 0;
        ptCopias = 0; ptFocoPosto = 0; ptDesde = SDL_GetTicks(); ptAba = 0; ptRolAlvo = 0;
        partes_lista_limpar(&ptL); ptL.estado = PARTES_BUSCANDO; ptL.atual = -1; ptNLinhas = 0;
      }
    } else if (ln->tipo == PR_ARQ) {
      int f = ln->idx;
      if (!partes_lista_copiar(&ptEscolhaL, &ptL)) return 1;
      ptEscolhaFonte = ptFonte; ptEscolhaK = f;
      ptEscolhaGeracao = listaGeracao;
      printf("[partes] file %d of %d picked in the files list (%s)\n", f + 1, ptL.n,
             ptL.arq[f].tipo == PARTE_EP ? "part" : ptL.arq[f].tipo == PARTE_ESPECIAL ? "special" : "extra");
      fflush(stdout);
      ptAberto = 0; aberta = 0;
    }
  }
  return 1;
}
static void ponteiroPartesLinha(int row, int b) { (void)b; ptFoco = row; }
static void ponteiroPartesFora(int a, int b) { (void)a; (void)b; ptAberto = 0; }
int stream_partes_escolheu(int *fonte, PartesLista *l, int *k) {
  if (ptEscolhaFonte < 0) return 0;
  if (p3Reload.phase == NV_P3_RELOAD_RETAINED) { ptEscolhaFonte = -1; return 0; }
  if (ptEscolhaGeracao != listaGeracao || ptEscolhaFonte >= n) {
    ptEscolhaFonte = -1;
    printf("[partes] the list changed under the pick; nothing to play\n");
    fflush(stdout);
    return 0;
  }
  if (fonte) *fonte = ptEscolhaFonte;
  if (l && !partes_lista_copiar(l, &ptEscolhaL)) { ptEscolhaFonte = -1; return 0; }
  if (k) *k = ptEscolhaK;
  ptEscolhaFonte = -1;
  return 1;
}
// O toque curto (ou o OK de sempre) numa linha da lista: a mesma acao de antes.
static void okNaLinha(void) {
  int i = filtrado(foco);
  if (i >= 0 && p3Reload.phase == NV_P3_RELOAD_RETAINED) return;
  if (i >= 0) { escolha=i; escolhaGeracao=listaGeracao; aberta=0; }
  else if (i <= -2) {
    OndeVer o;
    if (ondever_item(alvoPedido,-i-2,&o) && ondever_abrir(o.nome)!=ONDE_INFO) aberta=0;
  }
}

void stream_folha_evento(const SDL_Event *e) {
  if (folhaOpcoesEp) {
    if(!aberta || e->type!=SDL_KEYDOWN)return;
    SDL_Keycode k=e->key.keysym.sym;
    if(k==SDLK_ESCAPE || k==SDLK_AC_BACK ||
       k==SDLK_BACKSPACE || k==SDLK_DELETE) {aberta=0;return;}
    if(k==SDLK_UP && folhaOpcoesFoco>0)folhaOpcoesFoco--;
    if(k==SDLK_DOWN && folhaOpcoesFoco<2)folhaOpcoesFoco++;
    if((k==SDLK_RETURN || k==SDLK_KP_ENTER) && !e->key.repeat) {
      folhaOpcoesEscolha=folhaOpcoesFoco;
      aberta=0;
    }
    return;
  }
  // The Android IME owns text entry directly. Its full-value events are read
  // in stream_folha_atualizar; never open the app's separate keyboard modal.
  if (st_evento(e)) return;
  if (e->type == SDL_WINDOWEVENT && (e->window.event == SDL_WINDOWEVENT_FOCUS_LOST ||
      e->window.event == SDL_WINDOWEVENT_HIDDEN)) recarregarFonteConfirmacao = 0;
  if (aberta && recarregarFonteConfirmacao && e->type == SDL_KEYUP) {
    if (e->key.keysym.sym != recarregarFonteConfirmacao) return;
    recarregarFonteConfirmacao = 0;
    if (grupo == -1 && botaoDe(foco) == BT_RECARREGAR_FONTE && recarregarFontePode() &&
        player_recarregar_fonte(recarregarFonteContexto)) {
      escolha = -1; recarregar = 0; aberta = 0;
    }
    return;
  }
  if(aberta && detalheEvento(e)) return;
  if(aberta && partesEvento(e)) return;
  // SEGURAR OK NUMA FONTE (so onde partes_disponivel): o OK arma no KEYDOWN e
  // so age no KEYUP. Linha que nao aceita (canal, "Onde ver", cabecalho) segue
  // o caminho de antes, com o OK no KEYDOWN.
  if (aberta && grupo == 1 && p3Reload.phase != NV_P3_RELOAD_RETAINED &&
      (e->type == SDL_KEYDOWN || e->type == SDL_KEYUP)) {
    switch (ctxhold_evento(&folhaHold, e, linhaAceitaPartes(filtrado(foco)))) {
      case CTXH_CONSUMIDO:
        // OK afundou numa fonte: a busca comeca ja, na lista da memoria, para a
        // modal abrir pronta se o dedo segurar.
        if (e->type == SDL_KEYDOWN && !e->key.repeat && folhaHold.armado) {
          int i = filtrado(foco);
          if (linhaAceitaPartes(i)) partes_pedir_cedo(&lista[i], nomeFolha);
        }
        return;
      case CTXH_TOQUE: okNaLinha(); return;
      case CTXH_LONGO: { int i = filtrado(foco); if (linhaAceitaPartes(i)) partesAbrirPainel(i); } return;
      default: break;
    }
  }
#ifdef NV_TOUCH_UI
  if (toquerol_navegacao(e)) { toquerol_limpar(&toqueFontes); toquerol_limpar(&toqueFontesAbas); }
#endif
  if(!aberta || e->type!=SDL_KEYDOWN) return;
  SDL_Keycode k=e->key.keysym.sym;
  if(k==SDLK_UP||k==SDLK_DOWN||k==SDLK_LEFT||k==SDLK_RIGHT) {
    folhaNavegou=1;
    if (folhaReloadTopo && (grupo==1 || k==SDLK_LEFT || k==SDLK_RIGHT))
      folhaReloadTopo=0;
  }
  if (recarregarFonteConfirmacao && k != recarregarFonteConfirmacao)
    recarregarFonteConfirmacao = 0;
  if(k==SDLK_ESCAPE || k==SDLK_AC_BACK || k==SDLK_BACKSPACE || k==SDLK_DELETE) {aberta=0;return;}
  if(k==SDLK_r) {recarregar=1;return;}
  // An intentional navigation during the refresh overrides saved-focus replay.
  if (p3RestorePending && p3Reload.phase != NV_P3_RELOAD_RETAINED &&
      (k==SDLK_UP || k==SDLK_DOWN || k==SDLK_LEFT ||
       k==SDLK_RIGHT)) p3RestorePending = 0;
  montar(automaticaDaFolha());
  if (focoFixo>=0 && grupo==1) {
    int row=linhaDe(focoFixo);
    if(row>=0) { rolagem+=linhaTopo(row)-focoFixoY; foco=focoVisto=row; }
    focoFixo=-1;
  }
  int nf=nOrdem;
  if(grupo==1 && stream_detalhe_tecla_abre(e)) {
    int i=filtrado(foco);
    if(i>=0) detalheAbrir(&lista[i]);
    return;
  }
  // On an empty selector, Down/OK can still reach Reload with the remote.
  if (!nf && grupo == 1 && (k == SDLK_DOWN || k == SDLK_RETURN || k == SDLK_KP_ENTER)) {
    grupo = -1; foco = 0; return;
  }
  // Dynamic Clock: moving focus NEVER activates a different provider.
  // Down from Search, Reload or chips restores the active provider's last row.
  if ((folhaRelogio || folhaIlha()) && !canalFolha) {
    if (k == SDLK_UP) {
      if (grupo == 1 && foco > 0) foco--;
      else if (grupo == 1) { memoriaFolhaGuardar(); grupo = 0; abaFoco = filtro; }
      else if (grupo == 2) { grupo = 0; abaFoco = filtro; }
      else if (grupo == 0) { grupo = -1; foco = 0; }
    } else if (k == SDLK_DOWN) {
      if (grupo == 1) { if (foco < nf - 1) foco++; }
      else if (grupo == -2 || grupo == -1 || grupo == 0 || grupo == 2) {
        grupo = 1; memoriaFolhaRestaurar();
      }
    } else if (k == SDLK_LEFT || k == SDLK_RIGHT) {
      if (grupo == 1) {
        memoriaFolhaGuardar();
        if (k == SDLK_LEFT) grupo = -2;
        else { grupo = 0; abaFoco = 0; }
      } else if (grupo == -2 && k == SDLK_RIGHT) { grupo = -1; foco = 0; }
      else if (grupo == -1) {
        if (k == SDLK_LEFT) grupo = -2;
        else { grupo = 0; abaFoco = 0; }
      } else if (grupo == 0) {
        if (k == SDLK_LEFT && abaFoco == 0) { grupo = -1; foco = 0; }
        else if (k == SDLK_LEFT && abaFoco > 0) abaFoco--;
        else if (k == SDLK_RIGHT && abaFoco + 1 < nProvedores) abaFoco++;
      }
    } else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
      if (grupo == -2) {
        if (!e->key.repeat && buscaAnim >= 0.98f) abrirBuscaFolha();
      } else if (grupo == -1) recarregar = 1;
      else if (grupo == 0 && !e->key.repeat) {
        if (abaFoco < 0 || abaFoco >= nProvedores) abaFoco = 0;
        if (abaFoco == filtro) memoriaFolhaPrimeiro();
        else { filtroSelecionar(abaFoco); memoriaFolhaRestaurar(); }
        grupo = 1;
      } else if (grupo == 2) limparChips();
      else if (grupo == 1) okNaLinha();
    }
    return;
  }
  // ORDEM DO FOCO, de cima: fileira de botoes (grupo -1) -> abas de addon
  // (grupo 0) -> lista (grupo 1). CIMA na primeira linha vai as abas; CIMA
  // nas abas vai ao ultimo botao (Fechar, o mais perto do canto); BAIXO desce
  // na mesma ordem. ESQUERDA/DIREITA andam dentro da fileira de botoes, e nas
  // abas e na lista trocam de aba. Voltar fecha a folha de qualquer grupo.
  // `foco` e indice de BOTAO no cabecalho e de LINHA na lista: ao trocar de
  // grupo ele recomeca, senao descer do quarto botao caia na quarta linha.
  if(k==SDLK_UP) {
    if(grupo==1 && foco>0) foco--;
    else if(grupo==1) grupo=chipsOcultos(NULL,0)?2:0;
    else if(grupo==2) grupo=0;
    else if(grupo==0) {grupo=-1;foco=nBotoes()-1;}
  }
  if(k==SDLK_DOWN) {
    if(grupo==-2) { grupo=0; filtroSelecionar(0); foco=0; }
    else if(grupo==-1) grupo=0;
    else if(grupo==0) {grupo=chipsOcultos(NULL,0)?2:1;foco=0;}
    else if(grupo==2) {grupo=1;foco=0;}
    else if(foco<nf-1) foco++;
  }
  // The card's horizontal exits are deliberate shortcuts: Right -> All
  // streams, Left -> Search. No existing filter/tab behaviour is changed.
  if (grupo==1 && k==SDLK_RIGHT) { grupo=0; filtroSelecionar(0); foco=0; }
  else if (grupo==1 && k==SDLK_LEFT) { grupo=-2; filtroSelecionar(0); foco=0; rolagem=0; velRol=0; }
  else if (grupo==-2 && k==SDLK_RIGHT) { grupo=1; foco=0; }
  else if (grupo==0 && k==SDLK_LEFT && filtro==0) { grupo=-1; foco=0; }
  else if (grupo==-1 && k==SDLK_LEFT && foco==0) { grupo=-2; foco=0; }
  else if (grupo==-1 && k==SDLK_RIGHT) { grupo=0; filtroSelecionar(0); foco=0; }
  else if (grupo>=0 && (k==SDLK_LEFT || k==SDLK_RIGHT)) {
    int novo=filtro+(k==SDLK_RIGHT?1:-1);
    if(novo < 0) novo=0;
    if(novo>=nProvedores) novo=nProvedores-1;
    filtroSelecionar(novo);
    foco=0;rolagem=0;velRol=0;
  }
  if(grupo==-1 && (k==SDLK_LEFT || k==SDLK_RIGHT)) {
    foco+=k==SDLK_RIGHT?1:-1;
    if(foco<0) foco=0;
    if(foco>=nBotoes()) foco=nBotoes()-1;
  }
  if(k==SDLK_RETURN || k==SDLK_KP_ENTER) {
    if (grupo == -2) { if (!e->key.repeat && buscaAnim >= 0.98f) abrirBuscaFolha(); }
    else if(grupo==-1) {
      switch(botaoDe(foco)) {
        case BT_RECARREGAR: recarregar=1; break;
        case BT_RECARREGAR_FONTE:
          if (!e->key.repeat && !recarregarFonteConfirmacao && recarregarFontePode())
            recarregarFonteConfirmacao = k;
          break;
        // Fecha a folha junto: a imagem volta (ou nao) na propria tela do
        // player, e deixar a folha aberta em cima esconderia o resultado.
        case BT_SEM_HDR:    video_forcar_sdr(); aberta=0; break;
        case BT_SO_MP4:     soMp4 = !soMp4; rolagem=0;velRol=0; break;
        case BT_CACHE:      soCache = !soCache; rolagem=0;velRol=0; break;
        case BT_DUB:        soDub = !soDub; rolagem=0;velRol=0; break;
        default:            aberta=0; break;
      }
    }
    else if(grupo==0) {grupo=1;foco=0;}
    else if(grupo==2) limparChips();
    else okNaLinha();
  }
}
void stream_folha_atualizar(float dt, Uint32 agora) {
  int nf;
  if(folhaOpcoesEp) {
    // The compact options island doesn't build/filter stream rows every frame.
    if(aberta || anim>.001f)folhaGeometria();
    anim=anim_mola(anim,aberta?1.0f:0.0f,dt,NV_MOLA_TELA);
    if(!aberta && anim<.005f) {
      folhaOpcoesEp=0;
      folhaRelogio=0;
    }
    return;
  }
  // ST_TEXTO is the complete current value from Android's system IME. Apply
  // every change immediately so filtering never waits for the keyboard's Done.
  if (aberta && st_dono() == ST_BUSCA) {
    char texto[TECLADO_MAX + 1];
    int r = st_ler(ST_BUSCA, texto, sizeof texto);
    if (r == ST_TEXTO || r == ST_FIM) {
      // A focus event with unchanged search text must never reset the list.
      if (strcmp(folhaBusca, texto)) {
        p3RestorePending = 0; // explicit search wins over saved reload focus
        snprintf(folhaBusca, sizeof folhaBusca, "%s", texto);
        grupo = -2; foco = 0;
        montar(automaticaDaFolha());
      }
    } else if (r == ST_CANCELOU) {
      grupo = -2; // Keep the expanded search control and its last value.
    }
  }
  if (aberta || anim > 0.001f) {
    if (!folhaRelogio && !folhaIlha()) medirCabecalho();
    folhaGeometria();
  }
  anim=anim_mola(anim,aberta?1:0,dt,NV_MOLA_TELA);
  buscaAnim=anim_mola(buscaAnim,(aberta && (grupo==-2 || folhaBusca[0]))?1.0f:0.0f,dt,NV_MOLA_TELA);
  provChipOffset=anim_mola2(&provChipVel,provChipOffset,provChipTarget,dt,NV_MOLA2_SCROLL * 0.82f);
  if(!aberta) {
    if (st_dono() == ST_BUSCA) st_fechar(ST_BUSCA);
    detAberto=0; if (ptAberto) partes_cancelar(); ptAberto=0; ctxhold_cancelar(&folhaHold);
  }
  ptAnim=anim_mola(ptAnim,ptAberto?1:0,dt,NV_MOLA_TELA);
  if (ptAberto) {
    int e = partes_resultado(NULL);
    if (e != ptL.estado) {
      if (e == PARTES_VAZIO) partes_lista_limpar(&ptL);
      else e = partes_resultado(&ptL);
      ptFocoPosto = 0;
      ptMontar();
    }
    // O resultado do Airlock: so vale para o item que esta na modal (o pedido
    // pode ter saido de outra copia, ou de uma abertura anterior da modal).
    if (ptAirOcupado) {
      int lig = 0, r = partes_airlock_estado(&lig, ptAirMsg, sizeof ptAirMsg);
      if (r != 0) {
        ptAirOcupado = 0;
        if (ptAirItem != ptL.item || ptAirUsenet != ptL.usenet) ptAirMsg[0] = 0;
        else if (r == 1) ptL.airlock = lig;
        else if (!ptAirMsg[0]) snprintf(ptAirMsg, sizeof ptAirMsg, "%s", "Não foi possível agora. Tente novamente.");
      }
    }
    if (e == PARTES_PRONTO && !ptFocoPosto) {
      // Abre na aba e na linha do arquivo que toca (ou o da fonte).
      int t = ptTocando(), f = t >= 0 ? t : ptL.atual;
      ptAba = 0; ptCopias = 0;
      ptAbas();
      if (f >= 0 && f < ptL.n) for (int a2 = 0; a2 < ptNAbas; a2++) if (ptAbaTipos[a2] == ptL.arq[f].tipo) ptAba = a2;
      ptMontar();
      ptFoco = f >= 0 ? ptLinhaDoArquivo(f) : -1;
      if (ptFoco < 0) { ptFoco = ptPrimeira(); for (int r = 0; r < ptNLinhas; r++) if (ptLinhas[r].tipo == PR_ARQ) { ptFoco = r; break; } }
      ptFocoPosto = 1;
    } else if (e == PARTES_ESCOLHER && !ptFocoPosto) { ptFoco = 0; ptFocoPosto = 1; }
    if (ptFoco >= ptNLinhas) ptFoco = ptNLinhas > 0 ? ptNLinhas - 1 : 0;
    { float alvo = ptRolAlvo, jan = PT_JAN_H - 60.0f;
      float topo = ptNLinhas ? ptLinhas[ptFoco].y : 0, lh = ptNLinhas ? ptLinhas[ptFoco].h : PT_LINHA_H;
      // O separador logo acima da linha focada aparece junto.
      if (ptFoco > 0 && ptLinhas[ptFoco - 1].tipo == PR_TEMPORADA) topo = ptLinhas[ptFoco - 1].y;
      float fundo = ptNLinhas ? ptLinhas[ptFoco].y + lh : lh;
      if (topo < alvo) alvo = topo;
      if (fundo > alvo + jan) alvo = fundo - jan;
      if (alvo < 0) alvo = 0;
      ptRolAlvo = alvo;
      float d = ptRolAlvo - ptRol;
      ptRol = fabsf(d) < .5f ? ptRolAlvo : ptRol + d * (dt * 16 > 1 ? 1 : dt * 16); }
  }
  // O dedo ainda segura OK numa fonte: no limiar abre a lista de arquivos.
  if (aberta && !ptAberto && grupo == 1 && ctxhold_passo(&folhaHold, agora, 1)) {
    int i = filtrado(foco);
    if (linhaAceitaPartes(i)) partesAbrirPainel(i);
    ctxhold_cancelar(&folhaHold);
  }
  detAnim=anim_mola(detAnim,detAberto?1:0,dt,NV_MOLA_TELA);
  { float max=detAlt>0?detAlt:0; if(detRolAlvo>max) detRolAlvo=max;
    float d=detRolAlvo-detRol; detRol = fabsf(d)<.5f ? detRolAlvo : detRol+d*(dt*16>1?1:dt*16); }
  // FOLHA FECHADA E JA FORA DA TELA: nada a montar. Esta funcao roda todo
  // quadro em qualquer tela (app.c), e montar + stream_automatico percorrem
  // a lista inteira de fontes duas vezes: MEDIDO no Mac (06/10/2026), 1 ms
  // por quadro na pagina do titulo com 201 fontes e a folha fechada (~97% do
  // `upd`). Abrir (stream_folha_abrir), as teclas e o desenho montam de novo
  // por conta propria; o foco pedido com a folha fechada era sobrescrito ao
  // abrir, entao sai daqui tambem.
  if (!aberta && anim < .005f) { focoFixo = -1; folhaRelogio = 0; return; }
#ifdef NV_ANDROID
  // Keep cached layout/position, but stop expensive row preparation as soon
  // as the user closes the selector rather than waiting for its spring.
  if (!aberta && (folhaRelogio || folhaIlha()) && !canalFolha) return;
#endif
  // Geometry was updated above for every visible frame.
  // #205: a carta em foco que um fio de conferencia acabou de achar fora do
  // cache deixa o grupo por um lugar atras dos cached do seu grupo. Prender o
  // foco pelo indice ANTES do montar, com o Y da linha como ela esta agora —
  // depois do montar o focoFixo e reposto na linha nova (o mesmo padrao de
  // stream_lista_acrescentar).
  { int fl = atomic_exchange(&foraCacheFoco, -1);
    if (fl >= 0 && aberta && grupo == 1 && filtrado(foco) == fl) {
      focoFixo = fl;
      focoFixoY = foco >= 0 && foco < nOrdem ? linhaTopo(foco) : 0;
    } }
  montar(automaticaDaFolha());
#ifdef NV_ANDROID
  refinarCartoes(automaticaDaFolha());
#endif
  p3RestaurarAposResposta();
  if (folhaReloadTopo && filtro==0 && addons_estado()!=ADD_BUSCANDO && nOrdem>0) {
    grupo=1; foco=focoVisto=0; linhaAnt=-1; focoFixo=-1;
    rolagem=velRol=0; abreFoco=1; abreAnt=0;
    folhaReloadTopo=0;
  }
  // On failed recovery, focus the first AVAILABLE stream (not a rejected,
  // outside-cache or informational row). A user D-pad move takes precedence.
  if (p1RecuperacaoFoco) {
    if (folhaNavegou || !aberta) p1RecuperacaoFoco = 0;
    else if (grupo == 1) {
      for (int row = 0; row < nOrdem; row++) {
        int i = ordem[row];
        if (i < 0 || i >= n || !stream_fonte_disponivel(&lista[i])) continue;
        foco = focoVisto = row; linhaAnt = -1; abreFoco = 1;
        rolagem = fmaxf(0.0f, linhaTopo(row) - NV_TELA_H * 0.4f);
        p1RecuperacaoFoco = 0;
        break;
      }
    }
  }
  nf=nOrdem;
  if(grupo==2 && !chipsOcultos(NULL,0)) grupo=0;
  if(grupo==1 && foco>=nf) foco=nf>0?nf-1:0;
  {
    int linha = grupo==1 ? foco : -1;
    if (linha != focoVisto) {
      linhaAnt = focoVisto; abreAnt = abreFoco; abreFoco = 0; focoVisto = linha;
    }
  }
  abreFoco = anim_mola(abreFoco, 1, dt, NV_MOLA_TELA);
  abreAnt  = anim_mola(abreAnt, 0, dt, NV_MOLA_TELA);
  melhorFolha = automaticoDaFolhaModo();
#ifdef NV_ANDROID
  // In the Android Dynamic Clock selector, montar() deliberately disables
  // row-expansion animations (expansaoFoco/expansaoAnt = 0). It already ran
  // above this frame: repeating it here needlessly revisits all viewport
  // rows and can run JNI layout measurements on an underpowered TV CPU.
  // Keep the second pass in every other selector where focus expansion
  // really does require recomputing row geometry after the spring update.
  if ((!folhaRelogio && !folhaIlha()) || canalFolha)
#endif
    montar(automaticaDaFolha());
  if (focoFixo >= 0) {
    int r = grupo == 1 ? linhaDe(focoFixo) : -1;
    if (r >= 0) {
#ifdef NV_TOUCH_UI
      if (!toquerol_livre(&toqueFontes))
#endif
      rolagem += linhaTopo(r) - focoFixoY;
      foco = r; focoVisto = r;
    }
    focoFixo = -1;
  }
#ifdef NV_TOUCH_UI
  if (toquerol_livre(&toqueFontes)) { rolagem = toquerol_clamp(rolagem, 0, fmaxf(0, alturaTotal - areaLista() + 40)); velRol = 0; }
  else
#endif
  {
#ifdef NV_ANDROID
    if ((folhaRelogio || folhaIlha()) && !canalFolha)
      rolagem=nv_stream_scroll_step(&velRol,rolagem,alvoRolagem(),dt,NV_MOLA2_SCROLL * 0.82f);
    else
#endif
      rolagem=anim_mola2(&velRol,rolagem,alvoRolagem(),dt,NV_MOLA2_SCROLL);
  }
  memoriaFolhaGuardar();
}
int stream_folha_escolher_externo(int indice, unsigned geracao) {
  int valido = 0;
  if (!atomic_load(&androidSelectorAtivo)) return 0;
  pthread_mutex_lock(&verTrava);
  if (atomic_load(&androidSelectorAtivo) &&
      nv_p3_reload_selectable(&p3Reload, geracao, listaGeracao) &&
      indice >= 0 && indice < n) {
    atomic_store(&escolhaAndroidGeracao, geracao);
    atomic_store_explicit(&escolhaAndroid, indice, memory_order_release);
    valido = 1;
  }
  pthread_mutex_unlock(&verTrava);
  return valido;
}

void stream_folha_cancelar_externo(void) {
  atomic_store(&cancelarAndroid, 1);
}

int stream_folha_escolheu(int *out) {
  if (atomic_exchange(&cancelarAndroid, 0)) {
    aberta = 0; escolha = -1;
    atomic_store(&escolhaAndroid, -1);
    atomic_store(&androidSelectorAtivo, 0);
    return 0;
  }
  if (escolha < 0) {
    int externo = atomic_exchange_explicit(&escolhaAndroid, -1, memory_order_acq_rel);
    if (externo >= 0) {
      escolha = externo;
      escolhaGeracao = atomic_load(&escolhaAndroidGeracao);
      aberta = 0;
    }
  }
  if(escolha<0) return 0;
  // A resposta da busca pode substituir a lista entre o OK e este quadro.
  // O indice escolhido so vale na mesma lista e para o alvo pedido.
  if (escolha >= n || !nv_p3_reload_selectable(&p3Reload, escolhaGeracao, listaGeracao) ||
      (alvoPedido[0] && !stream_lista_do_alvo(alvoPedido))) {
    stream_folha_abrir();
    return 0;
  }
  if(out) *out=escolha;
  // An explicit new pick supersedes any old preferred/current release that
  // was still awaiting an addon callback from this reload.
  p3PreferredSaved = p3PlayingSaved = p3RestorePending = 0;
  escolha=-1; atomic_store(&androidSelectorAtivo, 0); return 1;
}
// PONTEIRO (#99): as mesmas variaveis das setas (grupo, foco, filtro). O
// provedor so troca no CLIQUE — trocar ao passar por cima mudaria a lista
// debaixo da mao. Clicar fora do painel fecha, como o Voltar.
static void ponteiroFolhaBotao(int i, int b) { (void)b; grupo = -1; foco = i; }
static void abrirBuscaFolha(void) {
  // Android's invisible EditText launches the native TV IME in place; the
  // search chip remains the visible field and receives live text updates.
  st_ime_abrir(ST_BUSCA, folhaBusca, TECLADO_MAX);
}
static void ponteiroFolhaBusca(int i, int b) {
  (void)i; (void)b;
  // Pointer/tap focuses and expands only. The keyboard opens on explicit OK.
  grupo = -2;
}
static void ponteiroFolhaDica(int i, int b) { (void)i; (void)b; grupo = 2; }
static void ponteiroFolhaLinha(int row, int b) { (void)b; folhaNavegou=1; grupo = 1; foco = row; }
static void filtroSelecionar(int novo) {
  if (novo != filtro) {
    trocaDesde = SDL_GetTicks();
    trocaDir = novo > filtro ? 1 : -1;
  }
  filtro = novo;
}
static void ponteiroFolhaFiltro(int i, int b) {
#ifdef NV_TOUCH_UI
  toquerol_limpar(&toqueFontes);
#endif
  (void)b;
  if (i < 0 || i >= nProvedores) return;
  if ((folhaRelogio || folhaIlha()) && !canalFolha) {
    memoriaFolhaGuardar();
    abaFoco = i;
    if (i == filtro) memoriaFolhaPrimeiro();
    else { filtroSelecionar(i); memoriaFolhaRestaurar(); }
    grupo = 1; folhaNavegou = 1;
    return;
  }
  folhaNavegou=1; filtroSelecionar(i); foco = 0; rolagem = 0; grupo = 1;
}
static void ponteiroFolhaFora(int a, int b) { (void)a; (void)b; aberta = 0; }

// Availability lives in its own tab so asynchronous responses cannot shift
// source indexes, focus or an in-progress debrid resolution.
//
// A LINHA DO SERVICO E A LINHA DA FONTE (dono, 03/10: "no source, a aba de
// streaming ta fora do padrao"). Era um cartao proprio: fundo em toda linha,
// foco num bloco CHEIO de acento com halo, logo a esquerda empurrando o
// texto para fora da coluna das outras abas e a acao numa terceira linha.
// Agora e a mesma anatomia da fonte: nome no TXT_CALLOUT na coluna `tx`,
// linha de apoio cinza onde a fonte tem os selos, e a coluna da direita com
// a marca do servico (as cores da marca ficam, como as logos dos selos) e a
// acao em cinza embaixo, no lugar do tamanho e do addon. Foco so pela
// superficie clara, sem acento e sem contorno.
static void desenharOnde(GfxRect r, float tx, float tr, const OndeVer *o, int selected, float a) {
  const int c = selected ? 255 : 205;
  const int cd = selected ? 180 : 130;
  const int cp = selected ? 150 : 110;
  const float side = 56.0f;   // era 40 (dono, 05/10: "muito pequeno"); cabe nos 112 da linha
  float colW, cy = r.y + 16.0f;
  const char *action;
  TxtLinha la;
  int state = ondever_estado(o->nome);
  // Logo de servico pedido pela largura com que desenha (side=56, cap 128
  // pelo piso) — o 640 unico decodificava ~1,6 MB para um selo de 40. Ver
  // tests/artemenor.c.
  GLuint logo = o->logo[0] ? tex_obter_larg(o->logo, side) : 0;
  action = state==ONDE_ABRIR ? "Abrir app" : state==ONDE_LOJA ? "Ver na loja"
         : state==ONDE_PROCURAR ? "Procurar na loja" : "Disponível neste serviço";
  la = txt_linha_corta(TXT_PG_FIM, action, cp, cp, cp - 2, 255, 260);
  colW = (float)la.w > side ? (float)la.w : side;
  if (logo) gfx_rect((GfxRect){tr - side, cy, side, side}, logo, GFX_CARD, 0, 0, 0, .2f, 1, 1, 1,
                     a * (selected ? 1.0f : .85f));
  txt_desenhar_alpha(la, tr - la.w, cy + side + 6.0f, a);
  txt_desenhar_alpha(txt_linha_corta(TXT_CALLOUT, o->nome, c, c, c - 2, 255, tr - tx - colW - 28.0f), tx, cy + 4.0f, a);
  txt_desenhar_alpha(txt_linha_corta(TXT_HERO_META, o->gratis ? "Grátis / com anúncios" : "Na assinatura",
                                     cd, cd, cd, 255, tr - tx - colW - 28.0f),
                     tx, cy + 44.0f + (FOLHA_SELO_H - 26.0f) * .5f, a);
}

// Texto em maiusculas espacadas da linha de marca e dos cabecalhos de grupo.
// i18n antes da caixa alta: a tabela de idioma guarda a frase normal.
// A FILEIRA DO PACOTE DE SELOS (selospacote.h): cada filtro que casou, na ordem
// do pacote. A imagem sai COMO O PACOTE A FEZ (textura normal, sem tinta e sem
// a marca clara — o pacote e colorido), na altura `h` e com a proporcao dela;
// sem imagem (ou imagem que nao baixou) vira uma pilula com o NOME e as cores
// do filtro. Para no `maxW`. Devolve a largura usada.
// `medir` = so a conta da largura, sem desenhar (quem ancora pela direita).
static float selosDesenharPacote(int pacote,const unsigned short *ids,int n,float x,float y,float maxW,float h,
                                 float a,float tom,int semResolucao,int medir) {
  const float gap = 8.0f, padX = 9.0f;
  float x0 = x;
  int k, colorido = ajustes_selos_coloridos();
  for (k = 0; k < n; k++) {
    const SeloFiltro *f = selospacote_filtro_pacote(pacote,ids[k]);
    float w, r, g, b, al;
    int pronta = 0;
    if (!f) continue;
    // A resolucao e o grupo da folha (e o titulo da fonte): fora da fileira.
    if (semResolucao && f->resolucao) continue;
    if (f->imagem[0]) {
      // Request higher resolution for TV-sized pack art.
      GLuint t = tex_obter_larg(f->imagem, 320);
      float asp = t ? tex_aspecto(f->imagem) : 0.0f;
      if (t && asp > 0.01f && f->arte == SELO_ARTE_BRANCA) {
        // PACOTES EMBUTIDOS (selospacote.h). Padrao: a arte e branca e a forma
        // mora no alfa, entao tinge no cinza da linha como os logos de sempre.
        // Colorido: cada selo numa PECA de base escura (a arte colorida e feita
        // para fundo escuro, e a linha em foco e clara), e o selo padrao que
        // cobre o que o colorido nao tem entra na mesma peca, em branco.
        if (colorido) {
          const float pad = 6.0f, sobra = 3.0f, ch = h + sobra * 2.0f, raio = 6.0f / ch;
          float ih = h;
          w = ih * asp;
          if (w > 144.0f) { w = 144.0f; ih = w / asp; }
          if (x + w + pad * 2.0f > x0 + maxW) break;
          if (!medir) {
            GfxRect p = (GfxRect){x, y - sobra, w + pad * 2.0f, ch};
            if (ajustes_vidro()) gfx_vidro_chip(p, raio, 0.88f, a);
            else { gfx_cor(p, raio, 0.10f, 0.11f, 0.13f, 0.88f * a);
                   gfx_anel(p, raio, 1.5f, 1.0f, 1.0f, 1.0f, 0.20f * a); }
            gfx_rect((GfxRect){x + pad, y + (h - ih) * .5f, w, ih}, t, GFX_MARCA, 0, 0, 0, 0.0f, 1, 1, 1, a);
          }
          x += w + pad * 2.0f + gap;
        } else {
          float ih = h;
          w = ih * asp;
          if (w > 160.0f) { w = 160.0f; ih = w / asp; }
          if (x + w > x0 + maxW) break;
          if (!medir)
            gfx_rect((GfxRect){x, y + (h - ih) * .5f, w, ih}, t, GFX_MARCA, 0, 0, 0, 0.0f, tom, tom, tom, a);
          x += w + 16.0f;
        }
        continue;
      }
      if (t && asp > 0.01f) {
        // Match official NuvioTV StreamImportedBadgeChip for Xperience and
        // other full-color badge images, NOT a hand-sized "4K" special case:
        // 20dp outer height, horizontal padding 3dp, vertical padding 2dp,
        // image box 34..92dp wide, fit without distorting its intrinsic ratio,
        // rounded image corners 6dp, provider-defined fill/border colors.
        // Our TV scene is virtual 1080p; h (32 here) scales the dp geometry.
        const float kdp = h / 20.0f;
        const float px = 3.0f * kdp, py = 2.0f * kdp;
        const float imageBoxH = h - 2.0f * py;
        const float naturalW = imageBoxH * asp;
        const float imageBoxW = fminf(92.0f * kdp, fmaxf(34.0f * kdp, naturalW));
        const float drawW = fminf(naturalW, imageBoxW);
        const float drawH = drawW / asp;
        const float chipW = imageBoxW + 2.0f * px;
        const float radiusPx = 6.0f * kdp;
        GfxRect chip = {x, y, chipW, h};
        GfxRect img = {x + px + (imageBoxW - drawW) * .5f,
                       y + (h - drawH) * .5f, drawW, drawH};
        float imgRadius = fminf(radiusPx, fminf(drawW, drawH) * .5f) / drawH;
        if (x + chipW > x0 + maxW) break;
        if (!medir) {
          // Official NuvioTV fills only on tagStyle == "filled"; simply
          // having a tagColor does not authorize painting an opaque chip.
          if (f->tagPreenchida && f->temTag && f->tag[3] > .01f)
            gfx_cor(chip, radiusPx / h, f->tag[0], f->tag[1],
                    f->tag[2], f->tag[3] * a);
          if (f->temBorda && f->borda[3] > .01f)
            gfx_anel(chip, radiusPx / h, 1.0f, f->borda[0],
                     f->borda[1], f->borda[2], f->borda[3] * a);
          gfx_tex_aspect_atual = 0.0f;
          gfx_rect(img, t, GFX_TEXTO, 0, 0, 0, imgRadius, 1, 1, 1, a);
        }
        x += chipW + gap;
        continue;
      }
      // Ainda baixando: guarda o lugar (a fileira nao pula quando chega) e nao
      // desenha. Se falhou, mostra o nome.
      pronta = tex_falhou(f->imagem);
      if (!pronta) {
        w = h * 2.0f;
        if (x + w > x0 + maxW) break;
        x += w + gap;
        continue;
      }
    }
    // pilula de texto
    { int tr = f->temTexto ? (int)(f->texto[0] * 255.0f + .5f) : 235,
          tg = f->temTexto ? (int)(f->texto[1] * 255.0f + .5f) : 235,
          tb = f->temTexto ? (int)(f->texto[2] * 255.0f + .5f) : 238;
      TxtLinha l = txt_linha_corta(TXT_MINI, f->nome, tr, tg, tb, 255, 200.0f);
      float ph = h + 6.0f, raio = 6.0f / ph;
      GfxRect p;
      w = (float)l.w + padX * 2.0f;
      if (x + w > x0 + maxW) break;
      if (!medir) {
        p = (GfxRect){x, y - 3.0f, w, ph};
        if (f->temTag) { r = f->tag[0]; g = f->tag[1]; b = f->tag[2]; al = f->tag[3]; }
        else { r = .10f; g = .11f; b = .13f; al = .88f; }
        if (al > 0.01f) gfx_cor(p, raio, r, g, b, al * a);
        if (f->temBorda && f->borda[3] > 0.01f)
          gfx_anel(p, raio, 1.5f, f->borda[0], f->borda[1], f->borda[2], f->borda[3] * a);
        else if (!f->temTag) gfx_anel(p, raio, 1.5f, .35f, .36f, .40f, .60f * a);
        txt_desenhar_alpha(l, x + padX, y + (h - (float)l.h) * .5f, a);
      }
      x += w + gap; }
  }
  return x > x0 ? x - x0 - gap : 0.0f;
}
static float selosDesenhar(const unsigned short *ids,int n,float x,float y,float maxW,float h,
                           float a,float tom,int semResolucao,int medir) {
  return selosDesenharPacote(-1,ids,n,x,y,maxW,h,a,tom,semResolucao,medir);
}
static float selosDeslocamento(int indice, float largura, float viewport, Uint32 agora) {
  float excesso = largura - viewport;
  const float velocidade = 42.0f; // px/s: deliberate, readable movement.
  const float pausa = 0.55f;
  float viagem, ciclo, t;
  if (indice < 0 || excesso <= 1.0f || ajustes_animacoes_reduzidas()) return 0.0f;
  viagem = excesso / velocidade;
  ciclo = pausa * 2.0f + viagem * 2.0f;
  if (ciclo <= 0.0f) return 0.0f;
  // One deliberate trip to the end and back. Do not turn this into a
  // perpetual marquee; after the return the focused strip rests at its start.
  t = (float)(agora - selosAnimDesde) * 0.001f;
  if (t >= ciclo || t < pausa) return 0.0f;
  t -= pausa;
  if (t < viagem) return t * velocidade;
  t -= viagem;
  if (t < pausa) return excesso;
  t -= pausa;
  return excesso - fminf(excesso, t * velocidade);
}

static float desenharSelosPacote(const Stream *s, float x, float y, float maxW, float h, float a,
                                 float tom, int semResolucao) {
  return selosDesenhar(s->selosPacote, (int)s->nSelosPacote, x, y, maxW, h, a, tom, semResolucao, 0);
}

// The playing source may use a different imported Fusion badge pack than
// the source selection list. Cache matches for its unchanged metadata, so
// player overlays never run regexes every frame.
static int playerBadgePack(int choice) {
  if(choice==0) return selospacote_ativo()==SELOS_LEGACY ? SELOS_LEGACY : -1;
  return choice>=2 ? choice-2 : choice;
}
static unsigned short playerBadgeIds[SELOS_MAX_CASADOS];
static int playerBadgeN, playerBadgeChoice=-1, playerBadgePointerRev=-1;
static const Stream *playerBadgePointer;
static unsigned playerBadgeVersion;
static const unsigned short *playerBadgeDo(const Stream *s,int *count,int *pacote) {
  int choice=selospacote_player_fonte();
  if(pacote)*pacote=playerBadgePack(choice);
  if(count)*count=0;
  if(!s||choice==1||playerBadgePack(choice)==SELOS_LEGACY)return NULL;
  if(choice==0) {
    if(count)*count=selosPacoteDa((Stream *)s);
    return s->selosPacote;
  }
  unsigned version=selospacote_versao();
  int rev=(int)atomic_load(&folhaRevisao);
  if(s!=playerBadgePointer||choice!=playerBadgeChoice||
     version!=playerBadgeVersion||rev!=playerBadgePointerRev) {
    const char *fields[]={s->arquivo,s->rotulo,s->descricao,s->provedor};
    playerBadgeN=selospacote_casar_pacote(playerBadgePack(choice),fields,4,playerBadgeIds,SELOS_MAX_CASADOS);
    playerBadgePointer=s;playerBadgeChoice=choice;
    playerBadgeVersion=version;playerBadgePointerRev=rev;
  }
  if(count)*count=playerBadgeN;
  return playerBadgeIds;
}
int stream_selos_ha(const Stream *s) {
  int count=0;playerBadgeDo(s,&count,NULL);return count>0;
}
float stream_selos_fileira(const Stream *s,float x,float y,float maxW,float h,float tom,float a) {
  int count=0,pacote=-1;
  const unsigned short *ids=playerBadgeDo(s,&count,&pacote);
  if(!ids||!count)return 0.0f;
  return selosDesenharPacote(pacote,ids,count,x,y,maxW,h,
                            ajustes_selos_coloridos()?a*.9f:a,tom,0,0);
}

// SELOS DO QUE ESTA TOCANDO (OSD do player): o pacote ativo casado com um
// texto montado do que o pipeline MEDIU ("4K Dolby Vision Dolby Atmos"). O
// casamento roda so quando o texto ou o pacote mudam (regex, nunca por quadro).
float stream_selos_medidos(const char *texto, float x, float y, float maxW, float h, float tom,
                           float a, int medir) {
  // The OSD can draw both its format row and an independent Fusion title row.
  // A one-entry cache constantly evicts one with the other, executing dozens
  // of badge regexes four times per frame. Cache by (text, pack, version).
  typedef struct {
    char texto[160];
    unsigned versao;
    int pacote, valid, n;
    unsigned short ids[SELOS_MAX_CASADOS];
  } MedidosCache;
  static MedidosCache slots[4];
  static unsigned replaceNext;
  MedidosCache *slot = NULL;
  int choice = selospacote_player_fonte();
  int pacote = playerBadgePack(choice);
  unsigned versao;
  if (choice == 1 || !texto || !texto[0]) return 0.0f;
  if (pacote == SELOS_LEGACY) return badges_desenhar_tom_medida(badges_detectar(texto),x,y,maxW,h,tom,tom,tom,a,medir);
  if (pacote < 0 && selospacote_ativo() < 0 && !selospacote_embutidos_ok()) return 0.0f;
  selospacote_colorido(ajustes_selos_coloridos());
  versao = selospacote_versao();
  for (int i = 0; i < 4; i++) {
    if (slots[i].valid && slots[i].versao == versao &&
        slots[i].pacote == pacote && !strcmp(slots[i].texto, texto)) {
      slot = &slots[i]; break;
    }
  }
  if (!slot) {
    slot = &slots[replaceNext++ % 4];
    slot->valid = 0;
    snprintf(slot->texto, sizeof slot->texto, "%s", texto);
    slot->versao = versao;
    slot->pacote = pacote;
    const char *campos[] = {slot->texto};
    slot->n = selospacote_casar_pacote(pacote, campos, 1,
                                      slot->ids, SELOS_MAX_CASADOS);
    slot->valid = 1;
  }
  if (!slot->n) return 0.0f;
  return selosDesenharPacote(pacote, slot->ids, slot->n, x, y, maxW, h,
                            ajustes_selos_coloridos() ? a * .9f : a, tom, 0, medir);
}

// Official NuvioTV's player badges consider BOTH live decoder properties and
// original stream filename/name metadata. Some properties (Atmos-in-MKV,
// HDR10+, DTS-HD) are not reliably reported by the video decoder alone.
// Match each source independently to avoid cross-field regex lookahead leaks.
// Do not regex-match again on each video frame; invalidate when source,
// playback data, selected pack, or imported badge rules change.
float stream_selos_player_titulo(const Stream *source, const char *medido,
                                float x, float y, float maxW, float h,
                                float tom, float alpha, int medir) {
  typedef struct {
    char playback[256];
    const Stream *source;
    unsigned listGeneration, version;
    int revision, choice, count, valid;
    unsigned short ids[SELOS_MAX_CASADOS];
  } PlayerTitleCache;
  static PlayerTitleCache cache;
  int choice = selospacote_player_fonte();
  int pacote = playerBadgePack(choice);
  // The embedded Xperience pack switches to its colored variant by settings.
  // Update that selector BEFORE reading the cache version.
  selospacote_colorido(ajustes_selos_coloridos());
  unsigned version = selospacote_versao();
  int rev = (int)atomic_load(&folhaRevisao);
  if (choice == 1 || (!source && (!medido || !medido[0]))) return 0.0f;
  if (pacote == SELOS_LEGACY) return medido ? badges_desenhar_tom_medida(badges_detectar(medido),x,y,maxW,h,tom,tom,tom,alpha,medir) : 0.0f;
  if (pacote < 0 && selospacote_ativo() < 0 && !selospacote_embutidos_ok())
    return 0.0f;
  if (!medido) medido = "";
  if (!cache.valid || cache.source != source || cache.choice != choice ||
      cache.version != version || cache.revision != rev ||
      cache.listGeneration != listaGeracao || strcmp(cache.playback, medido)) {
    unsigned short fromPlayback[SELOS_MAX_CASADOS];
    unsigned short fromSource[SELOS_MAX_CASADOS];
    int nPlay = 0, nSource = 0;
    const char *live[] = {medido};
    cache.valid = 0;
    cache.count = 0;
    if (medido[0])
      nPlay = selospacote_casar_pacote(pacote, live, 1,
                                      fromPlayback, SELOS_MAX_CASADOS);
    if (source) {
      const char *sourceText[] = {
        source->arquivo, source->rotulo, source->descricao, source->provedor
      };
      nSource = selospacote_casar_pacote(pacote, sourceText, 4,
                                        fromSource, SELOS_MAX_CASADOS);
    }
    // Prefer the real decoder's resolution over a source-name claim.
    // Do not show two conflicting resolution badges if the stream was
    // transcoded or the filename reports a different format.
    int haveResolution = 0;
    for (int pass = 0; pass < 2; pass++) {
      const unsigned short *matched = pass ? fromSource : fromPlayback;
      int count = pass ? nSource : nPlay;
      for (int j = 0; j < count && cache.count < SELOS_MAX_CASADOS; j++) {
        int duplicate = 0;
        const SeloFiltro *badge = selospacote_filtro_pacote(pacote, matched[j]);
        if (badge && badge->resolucao && haveResolution) continue;
        for (int k = 0; k < cache.count; k++)
          if (cache.ids[k] == matched[j]) { duplicate = 1; break; }
        if (!duplicate) {
          cache.ids[cache.count++] = matched[j];
          if (badge && badge->resolucao) haveResolution = 1;
        }
      }
    }
    snprintf(cache.playback, sizeof cache.playback, "%s", medido);
    cache.source = source;
    cache.listGeneration = listaGeracao;
    cache.version = version;
    cache.revision = rev;
    cache.choice = choice;
    cache.valid = 1;
  }
  if (!cache.count) return 0.0f;
  return selosDesenharPacote(pacote, cache.ids, cache.count, x, y,
                            maxW, h, alpha, tom, 0, medir);
}

static float caixaAlta(const char *s, int r, int g, int b, float x, float y, float a) {
  char up[160];
  size_t k;
  snprintf(up, sizeof up, "%s", i18n(s));
  for (k = 0; up[k]; k++)
    if (up[k] >= 'a' && up[k] <= 'z') up[k] = (char)(up[k] - 32);
    else if ((unsigned char)up[k] == 0xC3 && up[k+1] && (unsigned char)up[k+1] >= 0xA0 && (unsigned char)up[k+1] <= 0xBE)
      { up[k+1] = (char)((unsigned char)up[k+1] - 0x20); k++; }   /* à..þ -> À..Þ */
  return txt_tracking(TXT_MINI, up, r, g, b, x, y, a, 1.8f);
}


// CHIP DO CABECALHO: mais baixo e mais leve que a pilula primaria do app —
// e acao secundaria de uma folha, nao o Play. Repouso em branco a 8%, foco no
// acento com a tinta calculada, e `ligado` (o filtro MP4 ativo) num acento a
// 22% com texto no acento: estado, nao foco. Com icone E rotulo (o filtro em
// foco na fileira compacta), o icone vai a esquerda do rotulo.
#define FOLHA_CHIP_H 56.0f
#define FOLHA_CHIP_GAP 10.0f
#define FOLHA_LOGO_H 36.0f   // logo do titulo na linha: caixa da altura do nome
#define FOLHA_LOGO_VAO 12.0f // folga da logo ate a fileira de selos (dono, 05/10: "grudada")
#define FOLHA_LOGO_W 220.0f
static void chipFolha(GfxRect r, const char *rot, float rotW, const char *icone, int foco, int ligado, float a) {
  float ar, ag, ab;
  int c = 225, cr, cg, cb;
  ajustes_acento(&ar, &ag, &ab);
  if (foco) {
    if (ajustes_vidro()) gfx_vidro_pilula_cheia(r, .5f, 1.0f, a);
    else { botao_luz(r, .55f, a); gfx_cor(r, .5f, ar, ag, ab, a); }
    c = ajustes_tinta_foco();
  }
  else if (ligado) gfx_cor(r, .5f, ar, ag, ab, .22f * a);
  else if (ajustes_vidro()) gfx_cor(r, .5f, 1, 1, 1, .08f * a);
  else gfx_cor(r, .5f, .14f, .148f, .17f, a);
  cr = cg = cb = c;
  if (!foco && ligado) { cr = (int)(ar * 255); cg = (int)(ag * 255); cb = (int)(ab * 255); }
  float g = r.h * .42f;
  if (icone && !rot) {
    gfx_icone((GfxRect){ r.x + (r.w - g) * .5f, r.y + (r.h - g) * .5f, g, g }, icone,
              cr / 255.0f, cg / 255.0f, cb / 255.0f, a);
  } else if (icone) {
    TxtLinha l = txt_linha_corta(TXT_HERO_META, rot, cr, cg, cb, 255, rotW);
    float x0 = r.x + (r.w - g - 10.0f - l.w) * .5f;
    gfx_icone((GfxRect){ x0, r.y + (r.h - g) * .5f, g, g }, icone, cr / 255.0f, cg / 255.0f, cb / 255.0f, a);
    txt_desenhar_alpha(l, x0 + g + 10.0f, r.y + (r.h - l.h) * .5f, a);
  } else {
    TxtLinha l = txt_linha_corta(TXT_HERO_META, rot, cr, cg, cb, 255, rotW);
    txt_desenhar_alpha(l, r.x + (r.w - l.w) * .5f, r.y + (r.h - l.h) * .5f, a);
  }
}

// TODOS OS BOTOES NA LINHA DO TITULO (#202). Antes, com seis botoes (a LG tem
// "Sem HDR") ou em ingles/alemao, os filtros desciam para uma linha propria e
// a lista comecava 68 px mais baixo. Agora a fileira encolhe ate caber, em
// degraus, MEDIDO e nao suposto por lingua:
//   0. rotulos inteiros, folga de 20 de cada lado;
//   1. rotulos inteiros, folga de 14;
//   2. filtros viram discos de icone (Lucide), como Recarregar e Fechar; o
//      filtro EM FOCO abre o rotulo ao lado do icone quando o rotulo cabe
//      INTEIRO (reticencias em "Em cache" viravam "Em..."), e a linha do
//      kicker explica o que ele faz em qualquer caso.
// No degrau 2 o filtro ligado continua no acento, entao "qual esta ativo" se
// le sem foco. Se nem os discos couberem (titulo enorme), o titulo e cortado.
static float bwCab[BT_N], rotWCab[BT_N], titMaxCab, gapCab;
static const char *rotCab[BT_N], *icoCab[BT_N];
static int nivelCab;
static const char *iconeFiltro(int b) {
  return b == BT_SEM_HDR ? "aj_sun-dim" : b == BT_SO_MP4 ? "aj_film"
       : b == BT_CACHE ? "aj_zap" : b == BT_DUB ? "aj_languages" : NULL;
}
static void medirCabecalho(void) {
  float rw = FOLHA_W - FOLHA_PAD_E - FOLHA_PAD_D;
  float tit = (float)txt_linha(TXT_ILHA_TITULO, "Fontes", 255, 255, 255, 255).w;
  int nbt = nBotoes();
  // Search now lives outside the panel, so the title and actions use the full
  // header width on every TV size.
  float reservado = FOLHA_TXT + tit;
  float livre = rw - reservado - 24.0f, soma = 0;
  for (nivelCab = 0; nivelCab < 3; nivelCab++) {
    float pad = nivelCab == 0 ? 20.0f : 14.0f;
    gapCab = nivelCab < 2 ? FOLHA_CHIP_GAP : 8.0f;
    soma = (nbt - 1) * gapCab;
    for (int i = 0; i < nbt; i++) {
      int b = botaoDe(i);
      const char *ic = iconeBotao(b);
      rotWCab[i] = 0;
      if (ic) { icoCab[i] = ic; rotCab[i] = NULL; bwCab[i] = FOLHA_CHIP_H; }
      else if (nivelCab < 2) {
        icoCab[i] = NULL; rotCab[i] = rotuloBotao(b);
        rotWCab[i] = (float)txt_linha(TXT_HERO_META, rotCab[i], 255, 255, 255, 255).w;
        bwCab[i] = rotWCab[i] + 2 * pad;
      } else {
        icoCab[i] = iconeFiltro(b); rotCab[i] = NULL; bwCab[i] = FOLHA_CHIP_H;
      }
      soma += bwCab[i];
    }
    if (soma <= livre) break;
  }
  if (nivelCab == 3) nivelCab = 2, gapCab = 8.0f;
  // The playback-only seventh action must also fit beside the minimum
  // title on narrow TV layouts. Preserve chip height; trim only
  // horizontal padding and gaps after all labels have become icons.
  if (nivelCab == 2 && soma > livre) {
    float disco;
    gapCab = 4.0f;
    disco = (livre - (nbt - 1) * gapCab) / nbt;
    if (disco < 1.0f) disco = 1.0f;
    soma = (nbt - 1) * gapCab;
    for (int i = 0; i < nbt; i++) { bwCab[i] = disco; soma += disco; }
  }
  // Degrau 2: o filtro em foco abre o rotulo no espaco que sobrou.
  if (nivelCab == 2 && grupo == -1 && foco >= 0 && foco < nbt && !iconeBotao(botaoDe(foco))) {
    float g = FOLHA_CHIP_H * .42f, w, antes = bwCab[foco];
    rotCab[foco] = rotuloBotao(botaoDe(foco));
    w = (float)txt_linha(TXT_HERO_META, rotCab[foco], 255, 255, 255, 255).w + 1.0f;
    if (soma - antes + 16.0f + g + 10.0f + w + 18.0f > livre) rotCab[foco] = NULL;
    else { rotWCab[foco] = w; bwCab[foco] = 16.0f + g + 10.0f + w + 18.0f; soma += bwCab[foco] - antes; }
  }
  titMaxCab = rw - FOLHA_TXT - 24.0f - soma;
  if (titMaxCab < tit) titMaxCab = titMaxCab < 80.0f ? 80.0f : titMaxCab;
  else titMaxCab = tit + 1.0f;
}

static void stream_folha_desenharCorpo_(Uint32 agora);
static void corpoFolha(float x, float w, float anim, Uint32 agora, int ilha);
// MODAL DE DETALHES: cartao de vidro no meio da folha, veu sobre a lista.
// O corpo rola (CIMA/BAIXO) com esmaecido nas bordas; altura medida no proprio
// desenho (detAlt = o que passa da janela) e o alvo da rolagem preso nela.
#define DET_JAN_H   440.0f
#define DET_LD       30.0f
static void desenhaDetalhe(float x, float w, int ptr) {
  float a=detAnim;
  if(a<.01f) return;
  float ar,ag,ab; ajustes_acento(&ar,&ag,&ab);
  float cw=w-96.0f, ch=DET_JAN_H+150.0f;
  float cx=x+(w-cw)*.5f, cy=(NV_TELA_H-ch)*.5f+(1.0f-a)*16.0f;
  float pad=40.0f, ix=cx+pad, iw=cw-2*pad;
  // Veu so sobre a folha (a modal e dela): escurece a lista sem esconde-la.
  gfx_cor((GfxRect){x,0,w,NV_TELA_H},0,0,0,0,.55f*a);
  // The card fades WITH its contents (ajustes_ui_ilha_a). It used to stay at
  // full opacity while the veil and the text faded: on Back the list rows
  // showed through the glass under the fading text (ghosting, owner 20/10),
  // then the card popped away at the end.
  ajustes_ui_ilha_a((GfxRect){cx,cy,cw,ch},FOLHA_RAIO_IL*.8f,1,a);
  if(ptr) {
    ponteiro_alvo(0,0,NV_TELA_W,NV_TELA_H,NULL,ponteiroDetalhe,0,0);
    ponteiro_alvo(cx,cy,cw,ch,NULL,NULL,0,0);
  }
  float y=cy+34.0f;
  plrui_kicker("Detalhes da fonte",ix,y,243,242,239,a*.45f);
  gfx_icone((GfxRect){ix+iw-24,y-3,24,24},"aj_info",.7f,.7f,.7f,a*.8f);
  y+=34.0f;
  if(detProv[0]) txt_desenhar_alpha(txt_linha_corta(TXT_PAINEL_ITEM,detProv,(int)(ar*255),(int)(ag*255),(int)(ab*255),255,iw),ix,y,a);
  y+=48.0f;
  // CORPO ROLAVEL
  float jy=y, jh=DET_JAN_H-60.0f;
  gfx_recorte(ix-4,jy,iw+8,jh);
  float by=jy-detRol;
  if(detTit[0]) {
    by+=txt_bloco(TXT_PAINEL_ITEM,detTit,250,250,248,ix,by,iw,34.0f,a,0)+22.0f;
  }
  for(int legendas=0;legendas<2;legendas++) {
    const char *idiomas=legendas?detLegendas:detAudio;
    if(!idiomas[0]) continue;
    plrui_kicker(legendas?"Legendas":"Áudio",ix,by,243,242,239,a*.45f); by+=30.0f;
    by+=txt_bloco(TXT_PG_FIM,idiomas,200,200,198,ix,by,iw,DET_LD,a,0)+22.0f;
  }
  if(detArq[0]) {
    plrui_kicker("Arquivo",ix,by,243,242,239,a*.45f); by+=30.0f;
    by+=txt_bloco(TXT_PG_FIM,detArq,150,150,148,ix,by,iw,DET_LD,a,0)+22.0f;
  }
  if(detDesc[0]) {
    plrui_kicker("Descrição",ix,by,243,242,239,a*.45f); by+=30.0f;
    by+=txt_bloco(TXT_PG_FIM,detDesc,200,200,198,ix,by,iw,DET_LD,a,0);
  }
  { float total=by-(jy-detRol); detAlt=total>jh?total-jh:0; }
  // Esmaecido nas bordas, so quando ha para onde rolar.
  { float fr=jh<120?.5f:36.0f/jh;
    if(detRol>1.0f) { float e=detRol>30?1:detRol/30;
      gfx_rect((GfxRect){ix-4,jy,iw+8,40},0,GFX_BRILHO_TOPO,0,1.0f,0,0,.09f,.095f,.108f,.92f*e*a); }
    if(detRol<detAlt-1.0f) { float e=detAlt-detRol>30?1:(detAlt-detRol)/30; (void)fr;
      gfx_rect((GfxRect){ix-4,jy+jh-40,iw+8,40},0,GFX_BRILHO_TOPO,0,1.0f,.02f,0,.09f,.095f,.108f,.92f*e*a); } }
  gfx_sem_recorte();
  // Rodape: o que as teclas fazem.
  { const char *dica=detAlt>0?"↑ ↓ rola · OK ou Voltar fecha":"OK ou Voltar fecha";
    txt_desenhar_alpha(txt_linha_corta(TXT_PG_FIM,dica,120,120,118,255,iw),ix,cy+ch-pad-8,a); }
}
// A MODAL "ARQUIVOS DESTA FONTE": o mesmo cartao da de detalhes. Cada linha:
// "PARTE 2" (ou "EXTRA") e a marca no acento em cima, o nome do arquivo
// embaixo, o tamanho na coluna da direita.
static const char *ptMensagem(void) {
  if (ptSemCopias) return "Nenhuma outra cópia deste título no seu TorBox";
  switch (ptL.estado) {
    case PARTES_BUSCANDO:  // a busca segue no fundo; a modal nao espera para sempre
      return SDL_GetTicks() - ptDesde > 45000u ? "O TorBox não respondeu. Tente de novo." : "Procurando os arquivos no TorBox…";
    case PARTES_ADICIONANDO:
      return SDL_GetTicks() - ptDesde > 60000u ? "O TorBox não respondeu. Tente de novo." : "Adicionando ao seu TorBox…";
    case PARTES_SEM_CHAVE: return "Para ver os arquivos, adicione sua chave do TorBox em Ajustes > Integrações > Debrid";
    case PARTES_SEM_PLANO: return "Sua conta TorBox não permite uso pela API";
    case PARTES_NAO_ACHOU: return "Esta fonte não foi achada na sua conta TorBox";
    case PARTES_ESCOLHER:  return ptL.nCopias > 0 ? NULL : "Esta fonte não foi achada na sua conta TorBox";
    case PARTES_PRONTO:    return ptL.n > 0 || ptCopias ? NULL : "Esta fonte não foi achada na sua conta TorBox";
    default:               return "O TorBox não respondeu. Tente de novo.";
  }
}
// O tamanho em GB a direita da linha, como na folha.
static void ptTamanho(uint64_t bytes, int sel, float ix, float iw, float ry, float a) {
  TxtLinha lg, lu;
  char gb[24];
  int cg = sel ? 250 : 218;
  if (!bytes) return;
  snprintf(gb, sizeof gb, bytes >= (uint64_t)100 << 30 ? "%.0f" : "%.1f", (double)bytes / 1073741824.0);
  plrui_decimal(gb);
  lg = txt_linha(TXT_CW_TITULO, gb, cg, cg, cg - 2, 255);
  lu = txt_linha(TXT_PG_FIM, "GB", 120, 120, 118, 255);
  txt_desenhar_alpha(lu, ix + iw - lu.w, ry + 14 + (lg.h - lu.h) - 3, a);
  txt_desenhar_alpha(lg, ix + iw - lu.w - 6 - lg.w, ry + 14, a);
}
static void desenhaPartes(float x, float w, int ptr, Uint32 agora) {
  float a = ptAnim;
  const char *msg;
  int copias;
  if (a < .01f) return;
  float ar, ag, ab; ajustes_acento(&ar, &ag, &ab);
  int ai = (int)(ar * 255.0f + .5f), agi = (int)(ag * 255), abi = (int)(ab * 255);
  float cw = w - 96.0f, ch = PT_JAN_H + 150.0f;
  float cx = x + (w - cw) * .5f, cy = (NV_TELA_H - ch) * .5f + (1.0f - a) * 16.0f;
  float pad = 40.0f, ix = cx + pad, iw = cw - 2 * pad;
  gfx_cor((GfxRect){x, 0, w, NV_TELA_H}, 0, 0, 0, 0, .55f * a);
  ajustes_ui_ilha_a((GfxRect){cx, cy, cw, ch}, FOLHA_RAIO_IL * .8f, 1, a);   // fades with it (see desenhaDetalhe)
  if (ptr) {
    ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, ponteiroPartesFora, 0, 0);
    ponteiro_alvo(cx, cy, cw, ch, NULL, NULL, 0, 0);
  }
  copias = ptCopiasVisiveis();
  msg = ptMensagem();
  float y = cy + 34.0f;
  plrui_kicker(copias ? "Escolha uma cópia" : "Arquivos desta fonte", ix, y, 243, 242, 239, a * .45f);
  y += 34.0f;
  // A linha de baixo do titulo: o addon; com abas, as abas (← → troca).
  if (!msg && !copias && ptNAbas >= 2) {
    float tx = ix;
    int dois = 0;
    for (const char *c = alvoPedido; *c; c++) dois += *c == ':';
    for (int t = 0; t < ptNAbas; t++) {
      int tipo = ptAbaTipos[t], sel = t == ptAba;
      const char *nm = tipo == PARTE_EP ? (dois >= 2 ? "Episódios" : "Partes") : tipo == PARTE_ESPECIAL ? "Especiais" : "Extras";
      TxtLinha tl = txt_linha(TXT_PAINEL_ITEM, nm, sel ? ai : 150, sel ? agi : 150, sel ? abi : 148, 255);
      txt_desenhar_alpha(tl, tx, y, a);
      if (sel) gfx_cor((GfxRect){tx, y + tl.h + 4, tl.w, 3}, .5f, ar, ag, ab, a);
      tx += tl.w + 36;
    }
  } else if (copias && ptL.estado == PARTES_ESCOLHER) {
    txt_desenhar_alpha(txt_linha_corta(TXT_PG_FIM, "Esta fonte não está no seu TorBox. Escolha uma das suas cópias:", 200, 200, 198, 255, iw), ix, y + 6, a);
  } else if (ptProv[0])
    txt_desenhar_alpha(txt_linha_corta(TXT_PAINEL_ITEM, ptProv, ai, agi, abi, 255, iw), ix, y, a);
  y += 48.0f;
  float jy = y, jh = PT_JAN_H - 60.0f;
  if (msg) {
    txt_bloco(TXT_PG_FIM, msg, 200, 200, 198, ix, jy, iw, DET_LD, a, 0);
  } else {
    int tocando = ptTocando(), dois = 0;
    // EPISODIO (id com temporada e episodio): o pacote tem episodios, nao
    // partes de um filme — sem "PARTE N" nas linhas.
    for (const char *c = alvoPedido; *c; c++) dois += *c == ':';
    gfx_recorte(ix - 16, jy, iw + 32, jh);
    for (int r = 0; r < ptNLinhas; r++) {
      const PtLinha *ln = &ptLinhas[r];
      float ry = jy + ln->y - ptRol;
      int sel = r == ptFoco;
      if (ry + ln->h < jy || ry > jy + jh) continue;
      if (ln->tipo == PR_TEMPORADA) {
        char tt[48];
        if (ln->idx > 0) snprintf(tt, sizeof tt, i18n("Temporada %d"), ln->idx);
        else snprintf(tt, sizeof tt, "%s", i18n("Episódios"));
        caixaAlta(tt, 150, 150, 148, ix, ry + 18, a);
        gfx_cor((GfxRect){ix, ry + ln->h - 6, iw, 1}, 0, 1, 1, 1, .10f * a);
        continue;
      }
      GfxRect rr = {ix - 14, ry, iw + 28, ln->h - 6};
      if (sel && !gfx_foco_placa(rr, FOLHA_RAIO / rr.h, 1, a)) {
        if (ajustes_vidro()) gfx_cor(rr, FOLHA_RAIO / rr.h, 1, 1, 1, .12f * a);
        else gfx_cor(rr, FOLHA_RAIO / rr.h, .17f, .176f, .204f, a);
      }
      if (ptr) {
        float t = ry < jy ? jy : ry, b = ry + rr.h > jy + jh ? jy + jh : ry + rr.h;
        if (b > t) ponteiro_alvo(rr.x, t, rr.w, b - t, ponteiroPartesLinha, NULL, r, 0);
      }
      if (ln->tipo == PR_AIRLOCK) {
        // A MESMA LINHA de "Escolher outra copia" (64 px, so o titulo); o que o
        // TorBox recusou aparece em vermelho na direita.
        const char *tit = ptAirOcupado ? "Mudando o Airlock…" : ptL.airlock ? "Tirar do Airlock" : "Guardar no Airlock";
        TxtLinha tl = txt_linha_corta(TXT_PAINEL_ITEM, tit, sel ? 250 : 220, sel ? 250 : 220, sel ? 248 : 218, 255, iw - 40);
        txt_desenhar_alpha(tl, ix, ry + 16, a);
        if (ptAirMsg[0]) {
          float espaco = iw - tl.w - 32.0f;
          if (espaco > 80.0f) {
            TxtLinha el = txt_linha_corta(TXT_PG_FIM, ptAirMsg, 235, 130, 120, 255, espaco);
            txt_desenhar_alpha(el, ix + iw - el.w, ry + 20, a);
          }
        }
        continue;
      }
      if (ln->tipo == PR_ESCOLHER) {
        char cc[64];
        txt_desenhar_alpha(txt_linha_corta(TXT_PAINEL_ITEM, "Escolher outra cópia", sel ? 250 : 220, sel ? 250 : 220, sel ? 248 : 218, 255, iw - 200),
                           ix, ry + 16, a);
        if (ptL.nCopias > 0) {
          TxtLinha cl;
          snprintf(cc, sizeof cc, i18n("%d cópias"), ptL.nCopias);
          cl = txt_linha(TXT_PG_FIM, cc, 140, 140, 138, 255);
          txt_desenhar_alpha(cl, ix + iw - cl.w, ry + 20, a);
        }
        continue;
      }
      if (ln->tipo == PR_COPIA) {
        const ParteCopia *c = &ptL.copias[ln->idx];
        char tg[200] = "";
        float mx = ix;
        ptTamanho(c->epBytes, sel, ix, iw, ry, a);
        if (c->item == ptL.item && ptL.estado == PARTES_PRONTO)
          mx += caixaAlta("Cópia atual", ai, agi, abi, mx, ry + 12, a) + 18;
        if (c->tamanho == 2) mx += caixaAlta("Mesmo tamanho", ai, agi, abi, mx, ry + 12, a) + 18;
        if (c->grupo) mx += caixaAlta("Mesmo grupo", ai, agi, abi, mx, ry + 12, a) + 18;
        if (c->temporada > 0) { snprintf(tg, sizeof tg, i18n("Temporada %d"), c->temporada); mx += caixaAlta(tg, 150, 150, 148, mx, ry + 12, a) + 18; }
        snprintf(tg, sizeof tg, "%s%s", c->porque, c->porque[0] ? " · " : "");
        { size_t k = strlen(tg); snprintf(tg + k, sizeof tg - k, i18n("%d arquivos"), c->nArq); }
        txt_desenhar_alpha(txt_linha_corta(TXT_MINI, tg, 150, 150, 148, 255, ix + iw - 140 - mx), mx, ry + 13, a);
        txt_desenhar_alpha(txt_linha_corta(TXT_PG_FIM, c->nome, sel ? 250 : 205, sel ? 250 : 205, sel ? 248 : 203, 255,
                                           iw - 140), ix, ry + 44, a);
        continue;
      }
      { const ParteArq *f = &ptL.arq[ln->idx];
        int num = partes_numero(&ptL, ln->idx);
        char tag[48] = "";
        float mx = ix;
        ptTamanho(f->bytes, sel, ix, iw, ry, a);
        if (num > 0 && dois < 2) snprintf(tag, sizeof tag, i18n("Parte %d"), num);
        if (tag[0]) mx += caixaAlta(tag, ai, agi, abi, ix, ry + 12, a) + 18;
        if (ln->idx == tocando) {
          float w2 = caixaAlta("Reproduzindo agora", ai, agi, abi, mx, ry + 12, a);
          desenharAudioBars(mx + w2 + 12, ry + 13, 14, a, agora);
        } else if (ln->idx == ptL.atual) {
          gfx_cor((GfxRect){mx, ry + 17, 7, 7}, .5f, ar, ag, ab, a);
          caixaAlta("Arquivo do addon", 150, 150, 148, mx + 16, ry + 12, a);
        }
        txt_desenhar_alpha(txt_linha_corta(TXT_PG_FIM, f->nome, sel ? 250 : 205, sel ? 250 : 205, sel ? 248 : 203, 255,
                                           iw - 140), ix, ry + (tag[0] || ln->idx == tocando || ln->idx == ptL.atual ? 44 : 30), a); }
    }
    gfx_sem_recorte();
  }
  { const char *dica = msg ? "OK ou Voltar fecha" : copias ? "OK abre · Voltar volta"
                       : ptNAbas >= 2 ? "OK toca · ← → abas · Voltar fecha" : "OK toca · Voltar fecha";
    txt_desenhar_alpha(txt_linha_corta(TXT_PG_FIM, dica, 120, 120, 118, 255, iw), ix, cy + ch - pad - 8, a); }
}
// Camada ampliada (escala.h): o corpo desenha na tela virtual.
void stream_folha_desenhar(Uint32 agora) {
  ESCALA_INI();
  stream_folha_desenharCorpo_(agora);
  ESCALA_FIM();
}
static Uint32 folhaAgora;
// O corpo dentro da ilha (plrilha.h): `a` ja traz a entrada e a saida da
// forma, e a ilha segue chamando o ultimo corpo enquanto encolhe.
static void desenharBuscaExterna(GfxRect c, float a) {
  if (folhaOpcoesEp || !aberta || a < .01f) return;
  const int focada = grupo == -2;
  const float base = FOLHA_CHIP_H;
  const float pin = (FOLHA_ABAS_H - FOLHA_ABA_H) * .5f;
  float maxW = fminf(280.0f, c.x - 32.0f);
  if (maxW < base) maxW = base;
  float w = base + (maxW - base) * buscaAnim;
  float direita = c.x - 12.0f;
  // Align with the addon chips and keep the bar OUTSIDE the panel on its left.
  GfxRect r = { direita - w, folhaOY + FOLHA_ABAS_Y + pin, w, FOLHA_ABA_H };
  if (w <= base + 1.0f) {
    chipFolha(r, NULL, 0.0f, "aj_search", focada, 0, a);
  } else {
    // Fixed right edge: the bar grows left and the lens travels with its
    // leading edge, ending at the expanded bar's left side.
    chipFolha(r, "", 0.0f, NULL, focada, 0, a);
    float g = r.h * .42f;
    int tinta = focada ? ajustes_tinta_foco() : 225;
    gfx_icone((GfxRect){r.x + 14.0f, r.y + (r.h - g) * .5f, g, g},
              "aj_search", tinta / 255.0f, tinta / 255.0f, tinta / 255.0f, a);
    if (buscaAnim > .01f) {
      const char *rot = folhaBusca[0] ? folhaBusca : "Search streams";
      TxtLinha t = txt_linha_corta(TXT_HERO_META, rot, tinta, tinta, tinta, 255,
                                   fmaxf(0.0f, r.w - 58.0f));
      txt_desenhar_alpha(t, r.x + 14.0f + g + 10.0f,
                         r.y + (r.h - t.h) * .5f, a * buscaAnim);
    }
  }
  if (ponteiro_ativo() && a > .5f)
    ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroFolhaBusca, NULL, 0, 0);
}
static void corpoIlhaFolha(GfxRect c, float a, void *u) {
  (void)u;
  if (folhaRelogio && aberta && a > .5f && ponteiro_ativo()) ponteiro_camada();
  corpoFolha(c.x, c.w, a, folhaAgora, 1);
  // Search is outside the island bounds; release the rounded panel scissor first.
  gfx_sem_recorte();
  if(!folhaOpcoesEp)desenharBuscaExterna(c, a);
}
static void stream_folha_desenharCorpo_(Uint32 agora) {
#ifdef NV_ANDROID
  // Budget uploads across the whole selector frame, including the island.
  cardUploadsThisFrame = cardMissesThisFrame = 0;
  cardFrameFirstUse=cardTileUse+1;
#endif
  if(anim<.005f) return;
  folhaGeometria();
  folhaAgora = agora;
  if (folhaIlha()) {
    // O video sem veu cheio: so o degrade do lado da ilha, como Episodios e
    // Audio/Legendas.
    gfx_veu_css((GfxRect){0,0,NV_TELA_W,NV_TELA_H},plrilha_direita()?3:2,1.38f,1.0f,.42f*anim);
    if (!aberta) return;   // fechando: a ilha encolhe com o ultimo corpo
    { PlrIlhaPedido p;
      memset(&p,0,sizeof p);
      p.w = FOLHA_W;
      p.h = folhaIlhaH();
      p.semSombra = 1;
      p.corpo = corpoIlhaFolha;
      plrilha_pedir(&p); }
    return;
  }
  if (folhaRelogio) {
    if (aberta) { ilha_corpo(folhaOpcoesEp?570.0f:FOLHA_W, folhaBase + 16.0f - NV_ILHA_Y, corpoIlhaFolha, NULL); ilha_corpo_sem_sombra(); }
    return; // ilha_desenhar owns the surface, dim and closing.
  }
  float x=NV_TELA_W-FOLHA_W-FOLHA_MARGEM+(1-anim)*(FOLHA_W+FOLHA_MARGEM);
  // A FOLHA E UMA ILHA (dono, 02/10, mockups "Glass UI — ilha"): flutua a
  // NV_FOLHA_MARGEM das tres bordas, raio NV_FOLHA_RAIO, sombra curta e uma
  // luz larga no canto de cima — o mesmo material da ilha do relogio. O ajuste
  // de vidro escolhe o miolo: translucido (gfx_vidro_folha) ou solido.
  { const int vid = ajustes_vidro();
    GfxRect corpo={x,FOLHA_MARGEM,FOLHA_W,NV_TELA_H-2*FOLHA_MARGEM};
    gfx_cor((GfxRect){0,0,NV_TELA_W,NV_TELA_H},0,0,0,0,(vid?.30f:.42f)*anim);
    if (vid) gfx_vidro_folha(corpo,FOLHA_RAIO_IL/corpo.h,anim);
    else plrui_material_s(corpo,FOLHA_RAIO_IL,0,anim,1); }
  corpoFolha(x, FOLHA_W, anim, agora, 0);
}
// `anim` aqui e o alfa do corpo (sombra a variavel da mola de proposito: na
// ilha quem manda na opacidade e a forma, nao a mola da folha).
#ifdef NV_SHOT_HOOKS
float stream_folha_pilula_x(void) { return pillX; }
float stream_folha_topo(void) { return FOLHA_TOPO; }
static float folhaRecorteY;
float stream_folha_recorte_y(void) { return folhaRecorteY; }
#endif
static float trocaEase(Uint32 agora) {
  float t=(float)(agora-trocaDesde)/FOLHA_TROCA_MS;
  if(ajustes_animacoes_reduzidas()||t>=1.0f) return 1.0f;
  t=1.0f-t; return 1.0f-t*t*t;
}
static void folhaOptionsFocusTouch(int i,int unused) {
  (void)unused;
  if(i>=0 && i<3)folhaOpcoesFoco=i;
}
static void folhaOptionsSelectTouch(int i,int unused) {
  (void)unused;
  if(i>=0&&i<3) {
    folhaOpcoesFoco=i;folhaOpcoesEscolha=i;aberta=0;
  }
}
static void corpoFolha(float x, float w, float anim, Uint32 agora, int ilha) {
  if(folhaOpcoesEp) {
    // The island owns the glass surface and round corners: no black rectangle.
    // The header/search chrome belongs only to the expanded stream list.
    TxtLinha title=txt_linha(TXT_ILHA_TITULO,"Episode options",246,246,246,255);
    float ty=folhaOY+23.0f;
    txt_desenhar_alpha(title,x+30.0f,ty,anim);
    const char *names[3]={"Play manually","Play from beginning",
                          folhaOpcoesVisto?"Mark as unwatched":"Mark as watched"};
    const char *icons[3]={"","aj_rotate-ccw-clock",folhaOpcoesVisto?"aj_check-check":"aj_check"};
    for(int k=0;k<3;k++) {
      GfxRect pill={x+23.0f,ty+62.0f+k*79.0f,w-46.0f,67.0f};
      int focus=k==folhaOpcoesFoco;
      if(focus)gfx_cor(pill,.5f,.98f,.98f,.98f,anim);
      float ink=focus?.055f:1;
      GfxRect icon={pill.x+20.0f,pill.y+19.0f,30.0f,30.0f};
      if(k==0)episodeicon_draw(icon,ink,ink,ink,anim);
      else gfx_icone(icon,icons[k],ink,ink,ink,anim);
      TxtLinha t=txt_linha(TXT_CALLOUT,names[k],
                           focus?15:237,focus?15:237,focus?15:237,255);
      txt_desenhar_alpha(t,pill.x+69.0f,pill.y+(pill.h-t.h)*.5f,anim);
      if(ponteiro_ativo()&&aberta)
        ponteiro_alvo(pill.x,pill.y,pill.w,pill.h,folhaOptionsFocusTouch,folhaOptionsSelectTouch,k,0);
    }
    return;
  }
  float ar, ag, ab;
  int ai, nf, automatica, melhor;
  float lx=x+FOLHA_PAD_E, rw=w-FOLHA_PAD_E-FOLHA_PAD_D;
  float tx=lx+FOLHA_TXT, tr=lx+rw-FOLHA_TXT;
  const float oy=folhaOY;
  GfxRect ilhaR={x,0,w,NV_TELA_H};
  ajustes_acento(&ar,&ag,&ab);
  ai=(int)(ar*255.0f+.5f);
  if (folhaRelogio) ilhaR = (GfxRect){x, NV_ILHA_Y, w, folhaBase + 16.0f - NV_ILHA_Y};
  else if (ilha) plrilha_rect(&ilhaR);
  int ptr = aberta && anim > .5f && ponteiro_ativo();
  { int indiceFoco = grupo == 1 ? filtrado(foco) : -1;
    if (indiceFoco != selosAnimFoco || selosAnimGeracao != listaGeracao) {
      selosAnimFoco = indiceFoco;
      selosAnimGeracao = listaGeracao;
      selosAnimDesde = agora;
    }
  }
#ifdef NV_TOUCH_UI
  toquerol_vincular(&toqueFontes, (GfxRect){x, FOLHA_TOPO, w, areaLista()},
                   gfx_escala(), 0, alturaTotal - areaLista() + 40, 1, &rolagem);
  if (ptr) ponteiro_rolagem(toqueFontesRolar);
#endif
  if (ptr && ilha) {
    ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, ponteiroFolhaFora, 0, 0);
    ponteiro_alvo(ilhaR.x, ilhaR.y, ilhaR.w, ilhaR.h, NULL, NULL, 0, 0);
  } else if (ptr) {
    ponteiro_alvo(0, 0, x, NV_TELA_H, NULL, ponteiroFolhaFora, 0, 0);
    // O painel em si absorve o clique no vazio (nao fecha, nao da OK).
    ponteiro_alvo(x, 0, FOLHA_W, NV_TELA_H, NULL, NULL, 0, 0);
  }
  // Official Nuvio TV layout: one addon-chip row (Refresh, All, providers)
  // above a provider-grouped stream list. The title/detail page remains visible
  // beside the Dynamic Clock panel; no legacy title or filter toolbar.
  if (!folhaRelogio && !folhaIlha()) medirCabecalho();
  { float iw[14], sx, segY=FOLHA_ABAS_Y+oy;
    const float pin=(FOLHA_ABAS_H-FOLHA_ABA_H)*.5f;
    TxtLinha nome[14];
    char rot[14][128];
    folhaDados();
    for(int i=0;i<nProvedores;i++){
      int qidx=i;
      const char *base=i?provedores[i]:i18n("Todos");
      const char *status=contagemProvedorAba(i);
      // Keep names visible while the addon is loading; shimmer indicates work.
      if(status && provEstado[i] != ADDON_ABA_BUSCANDO)
        snprintf(rot[qidx],sizeof rot[qidx],"%s %s",base,status);
      else snprintf(rot[qidx],sizeof rot[qidx],"%s",base);
      nome[qidx]=txt_linha_corta(TXT_HERO_META,rot[qidx],235,235,235,255,260);
      iw[qidx]=(float)nome[qidx].w+36.0f;
    }
    // Refresh is the first chip. Rotate the actual arrow while loading.
    { GfxRect rr={lx-2.0f,segY+pin,FOLHA_ABA_H,FOLHA_ABA_H};
      if(ptr) ponteiro_alvo(rr.x,rr.y,rr.w,rr.h,ponteiroFolhaBotao,NULL,0,0);
      if(addons_ocupado()) {
        float spin=0.0f, cc=grupo==-1?ajustes_tinta_foco()/255.0f:.88f;
        if(!ajustes_animacoes_reduzidas()) spin=fmodf((float)agora*.0014f,1.0f)*6.2831853f;
        chipFolha(rr,NULL,0.0f,NULL,grupo==-1,0,anim);
        gfx_girar(spin,rr.x+rr.w*.5f,rr.y+rr.h*.5f);
        gfx_icone((GfxRect){rr.x+(rr.w-rr.h*.42f)*.5f,rr.y+(rr.h-rr.h*.42f)*.5f,
                            rr.h*.42f,rr.h*.42f},"aj_rotate-cw",cc,cc,cc,anim);
        gfx_sem_girar();
      } else chipFolha(rr,NULL,0.0f,"aj_rotate-cw",grupo==-1,0,anim);
    }
    sx=lx-2.0f+FOLHA_ABA_H+10.0f;
    float maxW=rw-(sx-(lx-2.0f));
    // Pin All beside Refresh. Only addon chips belong to the horizontal strip.
    float allW=iw[0]-6.0f, providerX=sx+allW+6.0f;
    float providerW=maxW-allW-6.0f, providerTotal=0.0f, providerOffset=0.0f;
    GfxRect allR={sx,segY+pin,allW,FOLHA_ABA_H};
    if (providerW < 0.0f) providerW=0.0f;
    for(int i=1;i<nProvedores;i++) providerTotal+=iw[i]+6.0f;
    if(ptr) ponteiro_alvo(allR.x,allR.y,allR.w,allR.h,NULL,ponteiroFolhaFiltro,0,0);
    const int chipEmFoco = (folhaRelogio || folhaIlha()) && !canalFolha ? abaFoco : filtro;
    chipFolha(allR,rot[0],(float)nome[0].w,NULL,grupo==0&&chipEmFoco==0,filtro==0,anim);
#ifdef NV_TOUCH_UI
    if(layout_modo_mobile()) {
      if(!toquerol_livre(&toqueFontesAbas)) toqueFontesAbasOffset=0.0f;
      toquerol_vincular(&toqueFontesAbas,(GfxRect){providerX,segY,providerW,FOLHA_ABAS_H},gfx_escala(),
                        0,fmaxf(0.0f,providerTotal-6.0f-providerW),0,&toqueFontesAbasOffset);
      providerOffset=toqueFontesAbasOffset;
    } else
#endif
    {
      float start=0.0f, end=0.0f, maxOffset=fmaxf(0.0f,providerTotal-6.0f-providerW);
      if(chipEmFoco>0 && chipEmFoco<nProvedores) {
        for(int i=1;i<chipEmFoco;i++) start+=iw[i]+6.0f;
        end=start+iw[chipEmFoco]-6.0f;
        if(end-provChipOffset>providerW) provChipTarget=end-providerW;
        else if(start<provChipOffset) provChipTarget=start;
      } else provChipTarget=0.0f;
      if(provChipTarget<0.0f) provChipTarget=0.0f;
      if(provChipTarget>maxOffset) provChipTarget=maxOffset;
      providerOffset=provChipOffset;
    }
    if(providerW>0.0f) {
      gfx_recorte(providerX,segY,providerW,FOLHA_ABAS_H);
      {
        float tabX=providerX-providerOffset;
        for(int i=1;i<nProvedores;i++) {
          GfxRect r={tabX,segY+pin,iw[i]-6.0f,FOLHA_ABA_H};
          int sel=i==filtro;
          if(r.x+r.w<=providerX || r.x>=providerX+providerW) { tabX+=iw[i]+6.0f; continue; }
          if(ptr) {
            float l=fmaxf(r.x,providerX), d=fminf(r.x+r.w,providerX+providerW);
            if(d>l) ponteiro_alvo(l,r.y,d-l,r.h,NULL,ponteiroFolhaFiltro,i,0);
          }
          chipFolha(r,rot[i],(float)nome[i].w,NULL,grupo==0&&chipEmFoco==i,sel,anim);
          if(provEstado[i]==ADDON_ABA_BUSCANDO && !ajustes_animacoes_reduzidas()) {
            float phase=fmodf((float)agora*.00085f+(float)i*.12f,1.0f);
            float wx=r.x-42.0f+phase*(r.w+84.0f);
            float left=fmaxf(providerX,wx),right=fminf(providerX+providerW,wx+42.0f);
            if(right>left) {
              gfx_recorte(left,r.y+3.0f,right-left,r.h-6.0f);
              TxtLinha glow=txt_linha_corta(TXT_HERO_META,rot[i],255,255,255,255,260);
              txt_desenhar_alpha(glow,r.x+(r.w-glow.w)*.5f,r.y+(r.h-glow.h)*.5f,anim*.78f);
              gfx_recorte(providerX,segY,providerW,FOLHA_ABAS_H);
            }
          }
          tabX+=iw[i]+6.0f;
        }
      }
      gfx_sem_recorte();
    }
  }
  // The list comes in from the side the new tab is on, fading up.
  const float animLista=anim, dxLista=trocaDir*28.0f*(1-trocaEase(agora));
  { float e=trocaEase(agora); anim*=.3f+.7f*e; lx+=dxLista; tx+=dxLista; tr+=dxLista; }
  automatica = automaticaDaFolha();
  melhor = melhorFolha = automaticoDaFolhaModo();
  montar(automatica);
  nf=nOrdem;
  { float cy = FOLHA_TOPO - (rolagem > 1.0f ? 0.0f : 8.0f);   // scrolled: no sliver of a cut row above the first card
#ifdef NV_SHOT_HOOKS
    folhaRecorteY = cy;
#endif
    gfx_recorte(x,cy,w,folhaBase-cy); }
  // Small placeholder cards while the first provider results are in flight.
  if(!nf&&filtro==0&&!folhaBusca[0]&&addons_estado()==ADD_BUSCANDO) {
    float pulse=ajustes_animacoes_reduzidas()?0.0f:
                (sinf((float)agora*.0045f)+1.0f)*.5f;
    for(int k=0;k<3;k++) {
      float sy=FOLHA_TOPO+(float)k*198.0f;
      GfxRect sk={lx,sy,rw,186.0f};
      if(sy>=folhaBase) break;
      gfx_cor(sk,FOLHA_RAIO/sk.h,.05f,.053f,.06f,.92f*anim);
      float shade=(.12f+.12f*pulse)*anim;
      gfx_cor((GfxRect){tx,sy+20.0f,190.0f,18.0f},.38f,1,1,1,shade);
      gfx_cor((GfxRect){tx,sy+53.0f,rw*.63f,22.0f},.32f,1,1,1,shade*.80f);
      gfx_cor((GfxRect){tx,sy+91.0f,rw*.84f,12.0f},.30f,1,1,1,shade*.62f);
      gfx_cor((GfxRect){tx,sy+116.0f,rw*.68f,12.0f},.30f,1,1,1,shade*.62f);
    }
  }
  // CABECALHOS DE GRUPO: "4K  ULTRA HD ........ 3 fontes", com um fio embaixo.
  for(int g=0;g<FOLHA_GRUPOS;g++){
    float y; char q[48];
    if(!secN[g]) continue;
    y=FOLHA_TOPO+secTopo(g)-rolagem;
    if(y+FOLHA_SEC_H<FOLHA_TOPO-8||y>NV_TELA_H) continue;
    { TxtLinha l=txt_linha(TXT_PAINEL_ITEM,GRUPO_NOME[g/2],242,242,240,255);
      txt_desenhar_alpha(l,tx,y+8,anim);
      // "4K  ULTRA HD  HDR": o nome da resolucao fica (dono gostou), e o
      // HDR vem no acento (e o que liga o modo da TV), o SDR no cinza.
      // Mesmo peso pequeno e espacado do "ULTRA HD" (dono, 02/10: "com o
      // mesmo peso menor e outra cor, que tava elegante"): o HDR num tom
      // champanhe — o acento puxado 60% para o cinza da legenda, para nao
      // gritar como selo — e o SDR num cinza um degrau mais claro.
      float hx=tx+l.w+16;
      if(GRUPO_SUB[g/2][0]) {
        hx+=caixaAlta(GRUPO_SUB[g/2],120,120,118,hx,y+15,anim)+10;
        hx+=caixaAlta("·",90,90,88,hx,y+15,anim)+10;
      }
      if(g%2==0) caixaAlta("HDR",(int)(120+(ai-120)*.45f),(int)(120+(ag*255-120)*.45f),(int)(118+(ab*255-118)*.45f)+18,hx,y+15,anim);
      else       caixaAlta("SDR",150,150,148,hx,y+15,anim); }
    snprintf(q,sizeof q,i18n(secN[g]==1?"%d fonte":"%d fontes"),secN[g]);
    { TxtLinha l=txt_linha(TXT_PG_FIM,q,110,110,108,255);
      txt_desenhar_alpha(l,tr-l.w,y+12,anim); }
    gfx_cor((GfxRect){lx,y+FOLHA_SEC_H-14,rw,1},0,1,1,1,.08f*anim);
  }
#ifdef NV_ANDROID
  // Protect the resident text of later visible cards before earlier misses
  // can overwrite their LRU slots. This does no JNI work or GPU uploads.
  if ((folhaRelogio || folhaIlha()) && !canalFolha) {
    for (int row=primeiraVisivel(rolagem-8);row<nf;row++) {
      float y=FOLHA_TOPO+linhaTopo(row)-rolagem;
      if (y>folhaBase) break;
      int k=ordem[row];
      if (k<0 || !lista[k].display.length) continue;
      TextoAddon *t=textoAddonDa(k);
      if (t->cardHeight<=0) continue;
      float provH=linhaCabProv && linhaCabProv[row]?FOLHA_PROV_H:0.0f;
      cardPinVisible(k,t->cardWidth,y+provH+FOLHA_TXT+FOLHA_SELO_NUVIO_H+8.0f);
    }
  }
#endif
  for(int row=primeiraVisivel(rolagem-8);row<nf;row++) {
    float y=FOLHA_TOPO+linhaTopo(row)-rolagem, h=linhaAltura(row), cy, colW, txtW;
    if (y>folhaBase) break;
    int i=ordem[row], sel=grupo==1&&foco==row;
    const Stream *s=i>=0?&lista[i]:NULL;
    uint64_t tira, logos;
    float provH = (i >= 0 && linhaCabProv && linhaCabProv[row]) ? FOLHA_PROV_H : 0.0f;
    float cardY = y + provH;
    if(y+h<FOLHA_TOPO-8 || y>NV_TELA_H) continue;
    GfxRect r={lx,cardY,rw,h-provH};
    // Match the official TV selector: a muted provider heading precedes the
    // first card from each addon, rather than repeating the addon beside every row.
    if (provH > 0.0f && s && s->provedor[0]) {
      TxtLinha prov = txt_linha_corta(TXT_PG_FIM, s->provedor, 150, 150, 148, 255, rw - 40.0f);
      txt_desenhar_alpha(prov, tx, y + (provH - (float)prov.h) * 0.5f, anim);
    }
    if (i <= -2) {
      OndeVer o;
      if (ptr) ponteiro_alvo(r.x,r.y,r.w,r.h,ponteiroFolhaLinha,NULL,row,0);
      if (sel) {
        if (!gfx_foco_placa(r,FOLHA_RAIO/h,1,anim)) {
          if (ajustes_vidro()) gfx_cor(r,FOLHA_RAIO/h,1,1,1,.12f*anim);
          else gfx_cor(r,FOLHA_RAIO/h,.17f,.176f,.204f,anim);
        }
      }
      if (ondever_item(alvoPedido,-i-2,&o)) desenharOnde(r,tx,tr,&o,sel,anim);
      continue;
    }
    if (i < 0) continue;
    if (ptr) {
      // The provider heading is informational; the card itself is the target.
      float t = cardY < FOLHA_TOPO ? FOLHA_TOPO : cardY;
      float b = cardY + r.h > NV_TELA_H ? NV_TELA_H : cardY + r.h;
      if (b > t) ponteiro_alvo(r.x, t, r.w, b - t, ponteiroFolhaLinha, NULL, row, 0);
    }
    if((folhaRelogio || folhaIlha()) && !canalFolha) {
      // Solid #000000 surface against the OLED background.
      gfx_cor(r,FOLHA_RAIO/r.h,0.0f,0.0f,0.0f,anim);
      if(sel) gfx_anel_fora(r,FOLHA_RAIO/r.h,0.0f,2.0f,1.0f,1.0f,1.0f,.95f*anim);
    } else if(sel){
      // Elevated official-style card surface plus the focused outline.
      if (!gfx_foco_placa(r,FOLHA_RAIO/r.h,1,anim)) {
        if (ajustes_vidro()) gfx_cor(r,FOLHA_RAIO/r.h,1,1,1,.12f*anim);
        else gfx_cor(r,FOLHA_RAIO/r.h,.17f,.176f,.204f,anim);
      }
      gfx_anel_fora(r,FOLHA_RAIO/r.h,0.0f,2.0f,1.0f,1.0f,1.0f,.96f*anim);
    } else {
      if (ajustes_vidro()) gfx_cor(r,FOLHA_RAIO/r.h,.24f,.25f,.28f,.42f*anim);
      else gfx_cor(r,FOLHA_RAIO/r.h,.14f,.15f,.17f,.92f*anim);
      gfx_anel(r,FOLHA_RAIO/r.h,1.0f,.34f,.36f,.40f,.18f*anim);
    }
    if((folhaRelogio || folhaIlha()) && !canalFolha) {
      // The chosen badge pack determines the badges. Original addon formatting
      // remains intact, regardless of which addon generated the streams.
      TextoAddon *t=textoAddonDa(i);
      const char *desc=descricaoAddon(s);
      float ty=cardY+14.0f, avail=tr-tx;
      // Render all lines even on unfocused rows; no expanding card animation.
#ifdef NV_ANDROID
      int nativeText = t->cardHeight > 0 && s->display.length;
      if (s->display.length) ty = cardY + FOLHA_TXT;
      if (!s->display.length)
#endif
        textoAddonMedirCompleto(t,s);
      if(selosPacoteVisiveis((Stream *)s)) {
        float tone=sel?.98f:.78f;
        float total=sel?selosDesenhar(s->selosPacote,(int)s->nSelosPacote,
                                     tx,ty,100000.0f,FOLHA_SELO_NUVIO_H,1.0f,tone,0,1):0.0f;
        if(sel&&total>avail) {
          float shift=selosDeslocamento(i,total,avail,agora);
          float clipTop=fmaxf(FOLHA_TOPO-(rolagem>1.0f?0.0f:8.0f),ty-2.0f);
          float clipBottom=fminf(folhaBase,ty+FOLHA_SELO_NUVIO_H+2.0f);
          gfx_recorte(tx,clipTop,avail,fmaxf(0,clipBottom-clipTop));
          selosDesenhar(s->selosPacote,(int)s->nSelosPacote,tx-shift,ty,
                        100000.0f,FOLHA_SELO_NUVIO_H,anim,tone,0,0);
          float clipY=FOLHA_TOPO-(rolagem>1.0f?0.0f:8.0f);
          gfx_recorte(x,clipY,w,folhaBase-clipY);
        } else desenharSelosPacote(s,tx,ty,avail,FOLHA_SELO_NUVIO_H,anim,tone,0);
      } else if(selospacote_ativo()<0) {
        uint64_t fallback=logosDa(s,0);
        float tone=sel?.98f:.78f;
        if(fallback) {
          if(ajustes_selos_coloridos())
            badges_desenhar_selos(fallback,tx,ty,avail,FOLHA_SELO_NUVIO_H,anim);
          else badges_desenhar_tom(fallback,tx,ty,avail,FOLHA_SELO_NUVIO_H,tone,tone,tone,anim);
        }
      }
      ty+=FOLHA_SELO_NUVIO_H+8.0f;
      // Content must never escape an estimated card or the list viewport.
      float textClipY=FOLHA_TOPO-(rolagem>1.0f?0.0f:8.0f);
      float textTop=fmaxf(textClipY,ty), textEnd=fminf(folhaBase,cardY+r.h-FOLHA_TXT*.5f);
      gfx_recorte(tx,textTop,avail,fmaxf(0,textEnd-textTop));
#ifdef NV_ANDROID
      if (s->display.length) {
        if (nativeText && drawCardText(i,t->cardWidth,t->cardHeight,&t->cardRetryAt,tx,ty,anim)) {
          t->cardWaitSince=0;
          gfx_recorte(x,textClipY,w,folhaBase-textClipY);
          continue;
        }
        // A new paragraph/tile is not a license to synchronously wrap and
        // rasterize the whole filename on the TV GL thread. Keep geometry
        // stable and show a transient placeholder while the worker catches up.
        if (!t->cardWaitSince) t->cardWaitSince=agora|1u;
        if ((Sint32)(agora-t->cardWaitSince)<4000 || fabsf(velRol)>20.0f || !aberta) {
          float shade=.13f*anim;
          gfx_cor((GfxRect){tx,ty+3,avail*.64f,16},.35f,1,1,1,shade);
          gfx_cor((GfxRect){tx,ty+32,avail*.88f,12},.35f,1,1,1,shade*.7f);
          gfx_cor((GfxRect){tx,ty+57,avail*.58f,12},.35f,1,1,1,shade*.7f);
          gfx_recorte(x,textClipY,w,folhaBase-textClipY);
          continue;
        }
        // Preserve complete textual fallback on worker failure, when idle.
        textoAddonMedirCompleto(t,s);
      }
#endif
      {
        int c=sel?255:232;
        txt_bloco_longas(TXT_CALLOUT,t->titulo,c,c,c-2,tx,ty,avail,34.0f,anim,0);
      }
      ty+=t->tituloH;
      if(desc[0]) {
        int c=sel?217:195;
        txt_bloco_longas(TXT_PG_FIM,desc,c,c,c,tx,ty,avail,FOLHA_ADDON_LD,anim,0);
        ty+=t->descHCompleta;
      }
      // No synthetic filename field: preserve the exact line structure
      // the stream addon supplied to name/description, like NuvioTV.
      gfx_recorte(x,textClipY,w,folhaBase-textClipY);
      continue;
    }
    // Official cards keep the add-on identity in the right column. File size
    // belongs with the badges, not as a large legacy metric above the provider.
    { TxtLinha lp;
      char pv[160];
      legendaProvedor(s,pv,sizeof pv);
      lp=txt_linha_corta(TXT_PG_FIM,pv,150,150,148,255,340);
      colW=lp.w;
      cy=cardY+20+(temMarca(i,automatica)?FOLHA_MARCA_H:0);
      txt_desenhar_tom(lp,tr-lp.w,cy+6,sel?1:110.0f/150,sel?1:110.0f/150,sel?1:108.0f/148,anim);
      // Dica da tecla Info/Amarela: so na linha em foco, no canto do addon.
      if(sel) gfx_icone((GfxRect){tr-lp.w-30,cy+9,20,20},"aj_info",.62f,.62f,.62f,anim*.85f); }
    txtW=tr-tx-colW-28;
    cy=cardY+20;
    // A MARCA: o que esta tocando (com o equalizador), a escolha anterior e a
    // automatica. Texto espacado no acento, e nao pilula: a pilula cheia era a
    // forma mais pesada da linha e o olho ia nela antes da qualidade.
    // O SELO "MELHOR PARA ESTA TV" mora na linha de marca, depois do texto
    // dela (ou sozinho): ao lado do titulo ele cortava o nome do conteudo.
    // So na fonte de maior pontuacao (stream_automatico: MP4/DV que a LG toca
    // primeiro), e e a unica forma cheia da lista — o olho vai nela.
    if(temMarca(i,automatica)){
      float mx=tx;
      int tf=ajustes_tinta_foco();
      if(i==atual){
        float w=caixaAlta("Reproduzindo agora",ai,(int)(ag*255),(int)(ab*255),tx,cy,anim);
        desenharAudioBars(tx+w+12,cy+1,14,anim,agora);
        mx=tx+w+12+FOLHA_AUDIO_N*(FOLHA_AUDIO_BAR*.5f+FOLHA_AUDIO_GAP*.6f)+18;
      } else if(i==preferida){
        const char *rot = i == automatica ? "Sua escolha anterior · automática" : "Sua escolha anterior";
        gfx_cor((GfxRect){tx,cy+5,7,7},.5f,ar,ag,ab,anim);
        mx=tx+16+caixaAlta(rot,ai,(int)(ag*255),(int)(ab*255),tx+16,cy,anim)+18;
      }
      // "MELHOR PARA ESTA TV" E MARCA, nao botao (Glass UI do player, 03/10):
      // o ponto e o texto espacado no acento, como as outras marcas — a
      // pilula cheia de acento era a forma mais pesada da lista.
      if(i==melhor && nOrdem>1){
        (void)tf;
        gfx_cor((GfxRect){mx,cy+5,7,7},.5f,ar,ag,ab,anim);
        // StreamFit (F03): the automatic pick is NOT changed by the measurement.
        // When its host was measured too slow for it, the mark keeps naming the
        // real choice but stops calling it the best for this TV.
        mx+=16+caixaAlta(fitPesada(i) ? "Escolha automática" : "Melhor para esta TV",
                         ai,(int)(ag*255),(int)(ab*255),mx+16,cy,anim)+18;
        // #284: no modo "do addon" a fileira de selos nao existe e a linha
        // nao dizia a resolucao; ela vai junto da marca ("4K · HDR10").
        if(ajustes_fonte_texto_addon()){
          char rs[16], fx[16], rq[40]; int hd;
          rotuloQualidade(s,rs,sizeof rs,fx,sizeof fx,&hd);
          snprintf(rq,sizeof rq,"%s · %s",rs,fx);
          mx+=caixaAlta(rq,ai,(int)(ag*255),(int)(ab*255),mx,cy,anim)+18;
        }
      }
      // StreamFit (F03): "above the connection" is a condition of this source on
      // this network, not a defect: champagne-grey like the HDR label, after any
      // other mark. It is why the row sits at the end of its group.
      if(!canalFolha && stream_vod_falhou_ha(i) >= 0) {
        char dica[80];
        snprintf(dica, sizeof dica, i18n("falhou há %d min"), (int)(stream_vod_falhou_ha(i) / 60));
        mx += caixaAlta(dica,135,130,125,mx,cy,anim)+18;
      }
      if(s->foraCache && !cacheConfirmado(s)) mx += caixaAlta("Fora do cache",185,179,171,mx,cy,anim)+18;
      if(fitPesada(i)){
        gfx_cor((GfxRect){mx,cy+5,7,7},.5f,.80f,.70f,.52f,anim);
        caixaAlta("Acima da conexão",204,178,132,mx+16,cy,anim);
      }
      cy+=FOLHA_MARCA_H;
    }
    // TITULO: o nome do conteudo (tituloConteudo). Fora do foco o titulo apaga um
    // degrau: com todas as linhas no mesmo branco a lista lia como uma massa
    // so (dono, 02/10: "tudo muito parecido").
    // O SELO "MELHOR PARA ESTA TV" vai ao lado do titulo, so na fonte de maior
    // pontuacao (stream_automatico: MP4/DV que a LG toca primeiro). E a unica
    // forma cheia da lista inteira, e por isso o olho vai nela.
    { char nome[96];
      int c=(s->naoVideo || (!canalFolha && stream_vod_falhou_ha(i) >= 0))?(sel?150:105):(sel?255:205);   // apagada: aviso ou fonte falhada
      char ep[64]="";
      float cacheW=desenharCache(s,tx,cy,anim*(sel?1.0f:.8f));
      float nx=tx+cacheW, nw=txtW-cacheW;
      if (nw < 0.0f) nw = 0.0f;
      tira=0;
      if(ajustes_fonte_texto_addon()) snprintf(nome,sizeof nome,"%s",textoAddonDa(i)->titulo);
      else tituloConteudo(s,nome,sizeof nome,ep,sizeof ep);
      { TxtLinha l=txt_linha_corta(TXT_CALLOUT,nome,255,255,253,255,nw);
        // LOGO DO TITULO no lugar do nome (ajuste em teste): a mesma logo do
        // hero/detalhe, encostada a esquerda numa caixa da altura do nome.
        // Sem logo (ausente ou ainda baixando) fica o nome escrito.
        const CatItem *ci = ajustes_fonte_texto_logo() && itemFolha >= 0 ? cat_item(itemFolha) : NULL;
        const char *lu = ci ? logotitulo_url(ci, FOLHA_LOGO_W) : NULL;
        GLuint lt = lu ? tex_obter_larg_qualquer(lu, FOLHA_LOGO_W) : 0;
        float la = lt ? tex_aspecto(lu) : 0.0f;
        if (lt && la > .01f) {
          float lh = FOLHA_LOGO_H, lw = lh * la;
          if (lw > FOLHA_LOGO_W) { lw = FOLHA_LOGO_W; lh = lw / la; }
          if (lw > nw) { lw = nw; lh = lw / la; }
          gfx_tex_aspect_atual = 0.0f;
          // A base da logo fica FOLHA_LOGO_VAO acima dos selos (que comecam em
          // cy + 40), e nao no meio da altura do nome: centrada, a logo de 40 px
          // encostava nos selos.
          gfx_rect((GfxRect){nx, floorf(cy + 40.0f - FOLHA_LOGO_VAO - lh), lw, lh}, lt,
                   tex_marca_escura(lu) ? GFX_MARCA : GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1,
                   anim * (sel ? 1.0f : .80f));
          l.w = (int)(lw + .5f);
        } else
        txt_desenhar_tom(l,nx,cy,c/255.0f,c/255.0f,(c-2)/253.0f,anim);
        if(ep[0]){ int ce=sel?175:135;
          TxtLinha le=txt_linha(TXT_PG_FIM,ep,175,175,175,255);
          // Na linha de base do nome, nao no meio da altura dele.
          if(l.w+14+le.w<=nw) txt_desenhar_tom(le,nx+l.w+14,cy+l.h-le.h-3,ce/175.0f,ce/175.0f,ce/175.0f,anim); } } }
    cy+=40;
    if(ajustes_fonte_texto_addon()) {
      cy+=desenharFaixas(s,tx,cy,tr-tx,sel,anim);
      TextoAddon *t=textoAddonDa(i);
      const char *desc=descricaoAddon(s);
      // Keep the addon description as one raw text block, like NuvioTV's
      // getDisplayDescription(); wrap to the card width instead of turning
      // emojis into replacement icons or truncating each fragment.
      float abr = grupo==1 && row==foco ? abreFoco : row==linhaAnt ? abreAnt : 0.0f;
      if (abr > .001f) textoAddonMedirCompleto(t, s);
      int linhasVisiveis=t->descLinhas;
      if(linhasVisiveis>FOLHA_ADDON_FECHADA) {
        linhasVisiveis=FOLHA_ADDON_FECHADA+(int)floorf((linhasVisiveis-FOLHA_ADDON_FECHADA)*abr);
      }
      if(linhasVisiveis>0 && desc[0]) {
        int c=sel?180:130;
        txt_bloco_corta(TXT_PG_FIM,desc,c,c,c,tx,cy,tr-tx,FOLHA_ADDON_LD,anim,linhasVisiveis);
      }
      if (abr > .02f) {
        const char *arq = arquivoDa(s);
        if (arq[0]) {
          char d[512];
          float descHVis=t->descHFechada+(t->descHCompleta-t->descHFechada)*abr;
          snprintf(d, sizeof d, "%s", arq);
          for (char *p = d; *p; p++) if ((unsigned char)*p < 32) *p = ' ';
          txt_bloco(TXT_PG_FIM, d, 125, 125, 123, tx,
                    cy + descHVis + 8.0f, tr - tx, 28.0f, anim * abr, 0);
        }
      }
      continue;
    }
    // FILEIRA DE LOGOS: o pacote branco que o app ja embarca (deploy/app/art/
    // badges, o mesmo "Ghost" do Xperience), tingido no cinza da linha. MP4
    // no acento no fim:
    // na LG e o container que vale escolher (ver pontos()).
    logos=logosDa(s,tira);
    { float t=sel?.78f:.52f, lw=0, mpW=0;
      // ROTULO DE QUALIDADE no inicio da fileira (#202): "4K · HDR10". A
      // resolucao no branco da linha, a faixa no champanhe do HDR ou no cinza
      // do SDR (as cores do cabecalho do grupo), e o resto da fileira anda
      // para a direita por ele.
      float tx0=tx, txtW0=txtW;
      { char rs[16], fx[16]; int hd;
        rotuloQualidade(s,rs,sizeof rs,fx,sizeof fx,&hd);
        int cr=sel?240:200;
        TxtLinha lr=txt_linha(TXT_HERO_META,rs,cr,cr,cr-2,255);
        TxtLinha ls=txt_linha(TXT_HERO_META,"·",100,100,98,255);
        TxtLinha lf=hd ? txt_linha(TXT_HERO_META,fx,(int)(120+(ai-120)*.45f),(int)(120+(ag*255-120)*.45f),(int)(118+(ab*255-118)*.45f)+18,255)
                       : txt_linha(TXT_HERO_META,fx,sel?170:140,sel?170:140,sel?168:138,255);
        float lx2=tx;
        txt_desenhar_alpha(lr,lx2,cy+(FOLHA_SELO_H-lr.h)*.5f,anim); lx2+=lr.w+9;
        txt_desenhar_alpha(ls,lx2,cy+(FOLHA_SELO_H-ls.h)*.5f,anim); lx2+=ls.w+9;
        txt_desenhar_alpha(lf,lx2,cy+(FOLHA_SELO_H-lf.h)*.5f,anim); lx2+=lf.w+26;
        tx0=lx2; txtW0=txtW-(lx2-tx); if(txtW0<80) txtW0=80; }
      int ehMp4=!strcmp(containerDa(s),"MP4");
      TxtLinha mp, sizeLine;
      char sizeLabel[40]="";
      float sizeW=0.0f;
      if(s->tamanhoBytes) {
        double gib=(double)s->tamanhoBytes/(1024.0*1024.0*1024.0);
        if(gib>=1.0) snprintf(sizeLabel,sizeof sizeLabel,"%.1f GB",floor(gib*10.0+0.5)/10.0);
        else snprintf(sizeLabel,sizeof sizeLabel,"%.0f MB",(double)s->tamanhoBytes/(1024.0*1024.0));
        sizeLine=txt_linha(TXT_HERO_META,sizeLabel,255,255,255,255);
        sizeW=(float)sizeLine.w+12.0f;
      }
      if(ehMp4){ mp=txt_linha(TXT_HERO_META,"MP4",ai,(int)(ag*255),(int)(ab*255),255); mpW=mp.w+18; }
      // TODOS OS LOGOS NA MESMA TINTA (dono, 02/10: "podemos deixar elas
      // todas brancas"). A rodada de "cor so no premium" deixava uns logos no
      // acento e outros brancos, e na TV isso lia como inconsistencia, nao
      // como hierarquia. O peso vem do brilho: apagado fora do foco, claro nele.
      // SELOS COLORIDOS (Ajustes, #198): o dono manteve a opcao (03/10). Ligada,
      // cada selo na peca da cor do seu grupo; desligada (o padrao do Glass
      // UI), todos na mesma tinta branca.
      float badgeMax = txtW0 - mpW - sizeW - (sizeW>0.0f?18.0f:0.0f);
      if (badgeMax < 0.0f) badgeMax = 0.0f;
      if(selosPacoteVisiveis((Stream *)s)) {
        if (sel) {
          float badgeTotal = selosDesenhar(s->selosPacote, (int)s->nSelosPacote,
                                           tx0, cy, 1000000.0f, FOLHA_SELO_H, 1.0f, t, 1, 1);
          if (badgeTotal > badgeMax) {
            float desloc = selosDeslocamento(i, badgeTotal, badgeMax, agora);
            float clipY = FOLHA_TOPO - (rolagem > 1.0f ? 0.0f : 8.0f);
            float clipTop=fmaxf(clipY,cy-3.0f), clipBottom=fminf(folhaBase,cy+FOLHA_SELO_H+3.0f);
            gfx_recorte(tx0,clipTop,badgeMax,fmaxf(0,clipBottom-clipTop));
            selosDesenhar(s->selosPacote, (int)s->nSelosPacote,
                           tx0 - desloc, cy, 1000000.0f, FOLHA_SELO_H,
                           ajustes_selos_coloridos()?anim:anim, t, 1, 0);
            // The badges scroll inside their viewport; trailing MP4/metadata
            // stays anchored after that viewport instead of being pushed off-row.
            lw = badgeMax;
            gfx_recorte(x, clipY, w, folhaBase - clipY);
          } else {
            lw=desenharSelosPacote(s,tx0,cy,badgeMax,FOLHA_SELO_H,
                                   ajustes_selos_coloridos()?anim*(sel?1.0f:.85f):anim,t,1);
          }
        } else {
          lw=desenharSelosPacote(s,tx0,cy,badgeMax,FOLHA_SELO_H,
                                 ajustes_selos_coloridos()?anim*.85f:anim,t,1);
        }
        // O Crave (servico canadense) nao esta em nenhum dos dois pacotes
        // embutidos: sai pela arte antiga para nao ser perdido.
        if(selospacote_ativo()<0 && (logos&badges_bit("p-crave"))) {
          float cw=badges_desenhar_tom(badges_bit("p-crave"),tx0+(lw>0?lw+16:0),cy,badgeMax-lw-16,FOLHA_SELO_H,t,t,t,anim);
          if(cw>0) lw+=(lw>0?16:0)+cw; }
      } else if(logos) lw=ajustes_selos_coloridos()
        ? badges_desenhar_selos(logos,tx0,cy,badgeMax,FOLHA_SELO_H,anim*(sel?1.0f:.85f))
        : badges_desenhar_tom(logos,tx0,cy,badgeMax,FOLHA_SELO_H,t,t,t,anim);
      else if(!ehMp4){ char d[sizeof s->descricao];
        snprintf(d,sizeof d,"%s",s->descricao);
        for(char *p=d;*p;p++)if((unsigned char)*p<32)*p=' ';
        int c=sel?180:130;
        txt_desenhar_alpha(txt_linha_corta(TXT_PG_FIM,d,c,c,c,255,badgeMax),tx0,cy+(FOLHA_SELO_H-26)*.5f,anim);
        if(sizeW>0.0f) lw=badgeMax; }
      if(sizeW>0.0f && lw+sizeW+18.0f<=txtW0) {
        float bx=tx0+(lw>0.0f?lw+18.0f:0.0f);
        GfxRect sr={bx,cy+(FOLHA_SELO_H-20.0f)*.5f,sizeW,20.0f};
        gfx_cor(sr,.30f,.04f,.047f,.05f,anim);
        gfx_anel(sr,.30f,1.0f,.18f,.19f,.20f,.65f*anim);
        txt_desenhar_alpha(sizeLine,bx+6.0f,cy+(FOLHA_SELO_H-sizeLine.h)*.5f,anim);
        lw+=(lw>0.0f?18.0f:0.0f)+sizeW;
      }
      if(ehMp4){ txt_desenhar_alpha(mp,tx0+(lw>0?lw+18:0),cy+(FOLHA_SELO_H-mp.h)*.5f,anim); lw+=(lw>0?18:0)+mp.w; }
      // O IDIOMA, em texto no fim da fileira (nao ha logo para ele).
      { const char *id=idiomaDa(s);
        if(id){ int c=sel?230:190;
          TxtLinha li=txt_linha(TXT_HERO_META,id,c,c,c,255);
          if(lw+18+li.w<=txtW0){ txt_desenhar_alpha(li,tx0+(lw>0?lw+18:0),cy+(FOLHA_SELO_H-li.h)*.5f,anim); lw+=(lw>0?18:0)+li.w; } } }
      if(s->naoVideo){ int c=sel?185:140;
        TxtLinha ln=txt_linha(TXT_HERO_META,"Não é vídeo",c,c-6,c-14,255);
        if(lw+18+ln.w<=txtW0) { txt_desenhar_alpha(ln,tx0+(lw>0?lw+18:0),cy+(FOLHA_SELO_H-ln.h)*.5f,anim); lw+=(lw>0?18:0)+ln.w; } }
      }
    cy+=FOLHA_SELO_H+12;
    cy+=desenharFaixas(s,tx,cy,tr-tx,sel,anim);
    // O ARQUIVO, so na linha em foco: e o que distingue duas fontes iguais
    // (grupo de release, versao), e em toda linha era ruido.
    { float a=(sel?abreFoco:row==linhaAnt?abreAnt:0);
      const char *arq=arquivoDa(s);
      if(a>.02f && arq[0]){ char d[512];
        snprintf(d,sizeof d,"%s",arq);
        for(char *p=d;*p;p++)if((unsigned char)*p<32)*p=' ';
        txt_bloco(TXT_PG_FIM,d,125,125,123,tx,cy,tr-tx,28.0f,anim*a,0); }
      if(a>.02f){ char f1[160], f2[128]; StreamfitClasse fc=fitTexto2(i,f1,sizeof f1,f2,sizeof f2);
        if(f1[0]){
        float fy=cy+(arq[0]?alturaArquivoDa(s):0.0f);
        int c=fc==SF_DESCONHECIDA?118:150;
        txt_desenhar_alpha(txt_linha_corta(TXT_PG_FIM,f1,c,c,c-2,255,tr-tx),tx,fy,anim*a);
        if(f2[0]){
          TxtLinha l2=fc==SF_PESADA ? txt_linha_corta(TXT_PG_FIM,f2,204,178,132,255,tr-tx)
                                    : txt_linha_corta(TXT_PG_FIM,f2,c,c,c-2,255,tr-tx);
          txt_desenhar_alpha(l2,tx,fy+FOLHA_FIT_H,anim*a); } } } }
  }
  #ifdef NV_ANDROID
  // Warm complete nearby descriptions after visible draws, with the same
  // texture upload budget. Never run an eager full-list rasterization.
  if (aberta && (folhaRelogio || folhaIlha()) && !canalFolha && filtro>=0) {
    int step=velRol<0 ? -1 : 1;
    int first=step<0 ? primeiraVisivel(rolagem)-1 : primeiraVisivel(rolagem+folhaBase-FOLHA_TOPO);
    for(int k=0;k<3 && cardUploadsThisFrame<CARD_UPLOADS_PER_FRAME && cardMissesThisFrame<8;k++) {
      int row=first+k*step;
      if(row<0 || row>=nOrdem || ordem[row]<0) continue;
      int i=ordem[row]; TextoAddon *t=textoAddonDa(i);
      if(t->cardHeight<=0 || t->cardWidth<=0 || !lista[i].display.length) continue;
      int edge=step<0 ? (t->cardHeight-1)/CARD_TILE_H*CARD_TILE_H : 0;
      for(int top=edge;top>=0 && top<t->cardHeight && abs(top-edge)<=CARD_TILE_H && cardUploadsThisFrame<CARD_UPLOADS_PER_FRAME && cardMissesThisFrame<8;top+=step*CARD_TILE_H) {
        int rows=t->cardHeight-top<CARD_TILE_H?t->cardHeight-top:CARD_TILE_H;
        (void)cardTile(i,t->cardWidth,top,rows,&t->cardRetryAt);
      }
    }
  }
  #endif
  // Top of the list: hard clip at the list top (gfx_recorte above). No dark
  // fade band under the tabs (owner: header shadow).
  // A FONTE DOS DADOS, como rodape da lista (era uma linha solta entre o
  // cabecalho e as abas, na borda do cartao e nao na coluna do texto).
  if (nf && filtro == -1)
    txt_desenhar_alpha(txt_linha_corta(TXT_PG_FIM,"Disponibilidade: TMDB / JustWatch. Abre o app, não o título.",110,110,108,255,tr-tx),
                       tx,FOLHA_TOPO+alturaTotal-rolagem+12.0f,anim);
  if(!nf && filtro == -1) {
    const int state=ondever_status(alvoPedido);
    const char *message=state==ONDE_BUSCANDO ? "Buscando onde assistir…" : state==ONDE_FALHOU ? "Não foi possível consultar a disponibilidade." : "Nenhum serviço informado para esta região.";
    txt_desenhar_alpha(txt_linha_corta(TXT_PG_FIM,message,160,164,172,255,rw),lx,FOLHA_TOPO+36,anim);
  }
  if (nf && filtro != -1 && dicaTorrentsAltura > 0 &&
      FOLHA_TOPO+alturaTotal-dicaTorrentsAltura-rolagem < folhaBase) {
    char texto[1536];
    if (dicaTorrents(texto, sizeof texto))
      txt_bloco(TXT_PG_FIM,texto,110,110,108,tx,
        FOLHA_TOPO+alturaTotal-dicaTorrentsAltura-rolagem+12,tr-tx,28,anim,0);
  }
  if(!nFiltrados() && filtro != -1 &&
     !(filtro==0 && !folhaBusca[0] && addons_estado()==ADD_BUSCANDO)) {
    // A FOLHA VAZIA DIZ A CAUSA (B6/#107, D5). So quando a lista esta vazia
    // de verdade (n == 0): lista cheia com filtro de provedor que nao casa
    // nada fica na frase generica, porque ali a causa e o filtro na tela.
    // Ordem: torrent descartado por falta de debrid primeiro (se havia fonte,
    // "os addons nao tem" seria falso), depois o resumo da consulta.
    char causa[160], frase[320];
    const char *s = fraseVazioAba(filtro);
    if (!s) s = addons_estado()==ADD_BUSCANDO?"Buscando fontes nos addons…":"Nenhuma fonte direta disponível. Use Recarregar para tentar novamente.";
    if (folhaBusca[0] && addons_estado()!=ADD_BUSCANDO) s = "Nenhuma fonte corresponde à busca.";
    if (!canalFolha && addons_estado()!=ADD_BUSCANDO && folhaBloqueada)
      s = "Nenhuma fonte passa pelos filtros";
    if (addons_estado()!=ADD_BUSCANDO && fraseVazioChips()) s = fraseVazioChips();
    if (addons_estado()!=ADD_BUSCANDO && n==0) {
      int tem = 0, p2p = stream_torrents_para_p2p();
      // #505: o descarte que pede P2P (o notWebReady do .tpk) nao e falta de
      // debrid — debrid ativo nao o oferece (fonteOferecida), e ligar uma
      // conta nao o traz de volta. A causa certa e o P2P desligado.
      if (p2p > 0) {
        snprintf(causa,sizeof causa,"%s",i18n("As fontes desta lista são P2P (torrent)"));
        tem = 1;
      } else if (descartadosSemDebrid - descartadosP2P > 0 && !debrid_ativo()) {
        snprintf(causa,sizeof causa,i18n("%d fontes precisam de uma conta de debrid, e nenhuma está ligada"),descartadosSemDebrid - descartadosP2P);
        tem = 1;
      } else tem = addons_motivo_vazio(causa,sizeof causa);
      if (tem) { snprintf(frase,sizeof frase,"%s. %s",causa,p2p > 0
          ? i18n("Ligue o P2P em Ajustes ou conecte uma conta de debrid.")
          : i18n("Use Recarregar para tentar novamente.")); s=frase; }
    }
    // Explicit empty state: never start the cinematic without a selected card.
    // Preserve the provider/network/debrid reason as a secondary explanation.
    if (addons_estado() != ADD_BUSCANDO) {
      txt_desenhar_alpha(txt_linha_corta(TXT_PAINEL_ITEM,i18n("No Streams Found"),
                           235,235,235,255,rw-52),tx,FOLHA_TOPO+14.0f,anim);
      txt_bloco(TXT_PG_FIM,s,196,199,204,tx,FOLHA_TOPO+57.0f,rw-52,28,anim,3);
    } else txt_bloco(TXT_PG_FIM,s,196,199,204,tx,FOLHA_TOPO+20,rw-52,28,anim,3);
  }
  // Overlay the message *after* card rendering: stale cards stay visibly
  // present, but the user can see why selecting them is temporarily disabled.
  if (p3Reload.phase == NV_P3_RELOAD_RETAINED && nf) {
    GfxRect aviso = {lx + 10.0f, folhaBase - 67.0f, rw - 20.0f, 50.0f};
    gfx_cor(aviso, .22f, 0.0f,0.0f,0.0f, .90f * anim);
    txt_desenhar_alpha(txt_linha_corta(TXT_PG_FIM,
      i18n("Refreshing streams… Previous results cannot be played yet."),
      200,202,207,255,rw-58),aviso.x+18.0f,aviso.y+14.0f,anim);
  }
  anim=animLista; lx-=dxLista; tx-=dxLista; tr-=dxLista;
  // Na ilha, de volta ao recorte dela (plrilha corta a forma inteira).
  if (ilha) gfx_recorte(ilhaR.x,ilhaR.y,ilhaR.w,ilhaR.h);
  else gfx_sem_recorte();
  if (detAnim > .01f) {
    desenhaDetalhe(x,w,ptr);
    if (ilha) gfx_recorte(ilhaR.x,ilhaR.y,ilhaR.w,ilhaR.h);
  }
  if (ptAnim > .01f) {
    desenhaPartes(x,w,ptr && ptAberto,agora);
    if (ilha) gfx_recorte(ilhaR.x,ilhaR.y,ilhaR.w,ilhaR.h);
  }
}

// A MEDIDA DE REDE DA FONTE QUE ESTA ABRINDO (o player expande o cartao de
// "Abrindo fonte"): a mesma evidencia da folha, agora, sem congelar nada. So
// devolve 1 quando ha medida real do host desta fonte (SF_BITRATE_ESTIMADO);
// qualquer outro caso (sem rede conhecida, sem tamanho, sem duracao, sem
// medida) e 0 e as linhas ficam vazias — nada de numero inventado.
int stream_fit_abrindo(const Stream *s, char *l1, size_t n1, char *l2, size_t n2) {
  StreamfitResultado r;
  if (n1) l1[0] = 0;
  if (n2) l2[0] = 0;
  if (!s) return 0;
  r = fitAutoResultado(s);
  if (r.razao != SF_BITRATE_ESTIMADO) return 0;
  fitLinhasDe(&r, l1, n1, l2, n2);
  return 1;
}
