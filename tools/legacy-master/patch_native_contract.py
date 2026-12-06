#!/usr/bin/env python3
"""Apply the reverse architecture's source-owned native contract to the pinned Legacy checkout."""
import pathlib
import sys
root = pathlib.Path(sys.argv[1])
edits = [
  [
    "src/player.c",
    "static void tocarFonte(const char *url) {\n#ifdef NV_ANDROID",
    "\n#ifdef NV_ANDROID\n/* Native UI owns the account/profile and the exact media identity. No result\n * is applied on a foreign profile visit, a different episode, or a later\n * manual unwatch. These snapshots live on the SDL event thread. */\nstatic struct {\n  int active, profile, t, e, tvdb, trusted;\n  unsigned serial;\n  uint64_t session;\n  long long started;\n  char id[96], type[8], vid[NV_STREAM_ID_CAP];\n  double basePos, baseDur;\n} hybridPlayback;\nstatic unsigned hybridSerial;\nstatic int hybridLaunch(const char *url, const CatItem *c) {\n  if (hybridPlayback.active) { player_hybrid_passo(); if (hybridPlayback.active) return 0; }\n  int t, e, idx;\n  char context[160], vid[NV_STREAM_ID_CAP] = \"\";\n  if (!c || !identidadeValida() || ehCanal() || jfid_e(c->imdb) ||\n      !p6HistoryPair(c, &t, &e) || strlen(c->imdb) >= sizeof hybridPlayback.id ||\n      strlen(c->tipo) >= sizeof hybridPlayback.type) return 0;\n  idx = cat_indice_por_imdb_tipo(c->imdb, c->tipo);\n  if (idx < 0 || !cat_id_stream(idx, t, e, vid, sizeof vid)) return 0;\n  memset(&hybridPlayback, 0, sizeof hybridPlayback);\n  hybridPlayback.serial = ++hybridSerial;\n  if (!hybridPlayback.serial) hybridPlayback.serial = ++hybridSerial;\n  hybridPlayback.session = itemSessao;\n  hybridPlayback.profile = perfis_ativo();\n  hybridPlayback.started = p6WatchStarted;\n  hybridPlayback.t = t; hybridPlayback.e = e;\n  hybridPlayback.tvdb = e > 0 ? p6EpIdentidade.tvdb : 0;\n  hybridPlayback.trusted = !semRetomada && (baseTocou == 1 || baseTocou == 2);\n  hybridPlayback.basePos = basePos; hybridPlayback.baseDur = baseDur;\n  snprintf(hybridPlayback.id, sizeof hybridPlayback.id, \"%s\", c->imdb);\n  snprintf(hybridPlayback.type, sizeof hybridPlayback.type, \"%s\", c->tipo);\n  snprintf(hybridPlayback.vid, sizeof hybridPlayback.vid, \"%s\", vid);\n  double resume = retomarFonteSeg >= 0.0 ? retomarFonteSeg : retomarSeg;\n  long long resumeMs = !semRetomada && isfinite(resume) && resume > 0.0 ? (long long)(resume * 1000.0) : 0;\n  int pct = !semRetomada && resumeMs == 0 ? retomarPct : 0;\n  snprintf(context, sizeof context, \"%u\\t%d\\t%d\\t%d\\t%lld\\t%d\",\n      hybridPlayback.serial, hybridPlayback.profile, t, e, resumeMs, pct);\n  if (!android_hybrid_open(url, c->titulo, video_cabecalhos(), c->imdb, c->tipo, vid, context)) return 0;\n  hybridPlayback.active = 1;\n  return 1;\n}\nvoid player_hybrid_passo(void) {\n  static Uint32 lastPoll;\n  if (!hybridPlayback.active) return;\n  Uint32 now = SDL_GetTicks();\n  if ((Uint32)(now - lastPoll) < 500u) return;\n  lastPoll = now;\n  char *result = android_hybrid_result();\n  if (!result) return;\n  unsigned serial = 0;\n  long long position = 0, duration = 0, viewed = 0;\n  int final = 0;\n  int fields = sscanf(result, \"%u\\t%lld\\t%lld\\t%lld\\t%d\", &serial, &position, &duration, &viewed, &final);\n  free(result);\n  if (fields != 5 || serial != hybridPlayback.serial) return;\n  if (final) hybridPlayback.active = 0;\n  if (!nv_perfil_sessao_atual(hybridPlayback.session) ||\n      !nv_perfil_sessao_travar(hybridPlayback.session)) return;\n  if (perfis_ativo() != hybridPlayback.profile) goto done;\n  if (position < 0 || duration < 60000 || position > duration + 1000 || viewed <= 0) goto done;\n  int idx = cat_indice_por_imdb_tipo(hybridPlayback.id, hybridPlayback.type);\n  if (idx < 0) goto done;\n  int t = hybridPlayback.t, e = hybridPlayback.e;\n  if (e > 0) {\n    if (hybridPlayback.tvdb > 0 && cat_episodio_por_tvdb) {\n      if (!cat_episodio_por_tvdb(idx, hybridPlayback.id, hybridPlayback.tvdb, &t, &e)) goto done;\n    } else if (cat_episodio_por_video) {\n      if (!cat_episodio_por_video(idx, hybridPlayback.id, hybridPlayback.vid, &t, &e)) goto done;\n    }\n    char vid[NV_STREAM_ID_CAP];\n    if (!cat_id_stream(idx, t, e, vid, sizeof vid) ||\n        strcmp(vid, hybridPlayback.vid)) goto done;\n  }\n  long long unwatch = 0;\n  if (contapend_intencao(hybridPlayback.id, hybridPlayback.type, t, e, &unwatch) == 0 &&\n      unwatch >= hybridPlayback.started) goto done;\n  double pos = fmin(position, duration) / 1000.0, dur = duration / 1000.0;\n  double base = hybridPlayback.trusted && fabs(hybridPlayback.baseDur - dur) <= fmax(5.0, dur * .02)\n      ? hybridPlayback.basePos : 0.0;\n  int watched = p6_watched_reached(pos, dur, 0.0, ajustes_cw_concluido(), base, viewed / 1000.0);\n  if (watched && (e > 0 ? vistoep_estado(hybridPlayback.id, t, e) :\n          cat_historico_estado_id(hybridPlayback.id, hybridPlayback.type)) != 1) {\n    int dest = visto_destinos();\n    if (!idbase_imdb_historico(hybridPlayback.id)) dest &= ~(VISTO_TRAKT | VISTO_SIMKL);\n    if (e > 0) {\n      /* Never publish a guessed Trakt episode mapping. */\n      if (hybridPlayback.tvdb <= 0) dest &= ~VISTO_TRAKT;\n      VistoPar pair = { (short)t, (short)e };\n      if (pair.temporada == t && pair.episodio == e &&\n          visto_episodio_reproducao(hybridPlayback.id, &pair, hybridPlayback.tvdb,\n                                  cat_versao_episodios(), dest) &&\n          contapend_intencao(hybridPlayback.id, hybridPlayback.type, t, e, NULL) == 1)\n        vistoep_definir(hybridPlayback.id, t, e, 1);\n    } else {\n      visto_titulo(hybridPlayback.id, hybridPlayback.type, NULL, 0, 1, dest);\n      if (contapend_intencao(hybridPlayback.id, hybridPlayback.type, t, e, NULL) == 1)\n        cat_historico_definir_id(hybridPlayback.id, hybridPlayback.type, 1);\n    }\n  }\n  if (cat_salvar_progresso_ep(idx, pos, dur, t, e, watched ? 2 : 3)) {\n    sync_sujar_progresso();\n    dados_sincronizar_logo();\n    if (final) home_registrar_retorno(idx, pos, dur);\n  }\ndone:\n  nv_perfil_sessao_destravar();\n}\n#endif\n\nstatic void tocarFonte(const char *url) {\n#ifdef NV_ANDROID"
  ],
  [
    "src/player.c",
    "  if (p6RestoreInternal) { p6RestoreInternal = 0; tocarFonteInterno(url); return; }\n  const CatItem *c = item();   // #501: Interno / Externo / Perguntar sempre\n  if (extplayer_tentar(url, c ? c->titulo : \"\", c && artehero_eh_anime(c), tocarFonteInterno, sairParaExterno)) return;\n#endif\n  tocarFonteInterno(url);",
    "  /* Android VOD has one owner: the imported official player. Never silently\n   * fall back to the old renderer if a structured request cannot be created.\n   * Trailer helpers retain their legacy JNI ABI separately. */\n  p6RestoreInternal = 0;\n  player_precarregar_cancelar(0);\n  retomamorna_cancelar();\n  cacheboost_backend_morno(0);\n  if (hybridLaunch(url, item())) { sairParaExterno(); return; }\n  player_toast(\"Official player unavailable for this source\", 3500u);\n  erroSemVideo();\n#else\n  tocarFonteInterno(url);\n#endif"
  ],
  [
    "src/player.c",
    "#include \"extplayer.h\"",
    "#include \"extplayer.h\"\n#ifdef NV_ANDROID\n#include \"android.h\"\n#include <stdlib.h>\n#endif"
  ],
  [
    "src/player.h",
    "void player_atualizar(float dt, Uint32 agora);",
    "void player_atualizar(float dt, Uint32 agora);\n#ifdef NV_ANDROID\nvoid player_hybrid_passo(void);\n#endif"
  ],
  [
    "src/app.c",
    "void app_atualizar(float dt, Uint32 agora) {",
    "void app_atualizar(float dt, Uint32 agora) {\n#ifdef NV_ANDROID\n  player_hybrid_passo();\n#endif"
  ],
  [
    "src/android.c",
    "// Players de video instalados:",
    "\nint android_hybrid_open(const char *url, const char *title, const char *headers,\n                        const char *id, const char *type, const char *vid, const char *context) {\n  JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();\n  jobject act = (jobject)SDL_AndroidGetActivity();\n  jclass cls = NULL;\n  jstring js[7] = { NULL };\n  const char *args[7] = { url, title, headers, id, type, vid, context };\n  int ok = 0, i;\n  if (!env || !act) return 0;\n  jmethodID m = metodo(env, act, &cls, \"abrirHybrid\",\n      \"(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;)Z\");\n  if (m && !(*env)->ExceptionCheck(env)) {\n    for (i = 0; i < 7; i++) {\n      js[i] = (*env)->NewStringUTF(env, args[i] ? args[i] : \"\");\n      if (!js[i] || (*env)->ExceptionCheck(env)) break;\n    }\n    if (i == 7) ok = (*env)->CallBooleanMethod(env, act, m, js[0], js[1], js[2], js[3], js[4], js[5], js[6]) ? 1 : 0;\n  }\n  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); ok = 0; }\n  for (i = 0; i < 7; i++) if (js[i]) (*env)->DeleteLocalRef(env, js[i]);\n  if (cls) (*env)->DeleteLocalRef(env, cls);\n  (*env)->DeleteLocalRef(env, act);\n  return ok;\n}\nchar *android_hybrid_result(void) {\n  JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();\n  jobject act = (jobject)SDL_AndroidGetActivity();\n  jclass cls = NULL;\n  char *result = NULL;\n  if (!env || !act) return NULL;\n  jmethodID m = metodo(env, act, &cls, \"hybridProgress\", \"()Ljava/lang/String;\");\n  if (m && !(*env)->ExceptionCheck(env)) {\n    jstring js = (jstring)(*env)->CallObjectMethod(env, act, m);\n    if (js && !(*env)->ExceptionCheck(env)) {\n      const char *value = (*env)->GetStringUTFChars(env, js, NULL);\n      if (value) {\n        if (*value) result = strdup(value);\n        (*env)->ReleaseStringUTFChars(env, js, value);\n      }\n    }\n    if (js) (*env)->DeleteLocalRef(env, js);\n  }\n  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); free(result); result = NULL; }\n  if (cls) (*env)->DeleteLocalRef(env, cls);\n  (*env)->DeleteLocalRef(env, act);\n  return result;\n}\n\n// Players de video instalados:"
  ],
  [
    "src/android.h",
    "int android_abrir_externo(const char *url, const char *titulo, const char *pacote);",
    "int android_abrir_externo(const char *url, const char *titulo, const char *pacote);\nint android_hybrid_open(const char *, const char *, const char *, const char *, const char *, const char *, const char *);\nchar *android_hybrid_result(void);"
  ],
  [
    "src/ajustes.c",
    "  if (b >= 0 && b < 3) return V_PLAYER_EXTERNO[b];",
    "#ifdef NV_ANDROID\n  /* The native setting remains readable for migration, but Android VOD no\n   * longer dispatches to a second engine or an external package. */\n  (void)b;\n  return \"NuvioTV\";\n#else\n  if (b >= 0 && b < 3) return V_PLAYER_EXTERNO[b];\n#endif"
  ],
  [
    "src/player.c",
    "  return preTituloCriar(indiceCatalogo, t, e, stream_item(indiceFonte), token, 0);",
    "  /* Native VOD preloading must never acquire the official player's decoder. */\n  (void)indiceCatalogo; (void)t; (void)e; (void)indiceFonte; (void)token;\n  return 0;"
  ],
  [
    "src/player.c",
    "  return preTituloCriar(indiceCatalogo, t, e, s, token, 1);",
    "  (void)indiceCatalogo; (void)t; (void)e; (void)s; (void)token;\n  return 0;"
  ],
  [
    "src/app.c",
    "  { static int morno = -1; int ligado = ajustes_retomada_morna();",
    "  { static int morno = -1; int ligado =\n#ifdef NV_ANDROID\n      0;\n#else\n      ajustes_retomada_morna();\n#endif"
  ],
  [
    "src/app.c",
    "      if (ajustes_retomada_morna() && !player_retido() && !player_aberto() &&",
    "      if (\n#ifdef NV_ANDROID\n          0 &&\n#endif\n          ajustes_retomada_morna() && !player_retido() && !player_aberto() &&"
  ],
  [
    "src/ajustes.c",
    "#ifndef NV_ANDROID\n  if (op == AJ_PLAYER_EXTERNO || op == AJ_PLAYER_ANIME) return 1;   // #501: so ha outro player no Android\n#endif",
    "  if (op == AJ_PLAYER_EXTERNO || op == AJ_PLAYER_ANIME) return 1;   // Only official VOD playback in this experiment"
  ]
]
for file, old, new in edits:
    path = root / file
    source = path.read_text(encoding="utf-8")
    if source.count(old) != 1:
        raise SystemExit(f"Native bridge anchor mismatch: {file}: {old[:80]}")
    path.write_text(source.replace(old, new, 1), encoding="utf-8")
print("Legacy-owned profile request; Android VOD path is official-only, warm/prepared Legacy VOD disabled.")
