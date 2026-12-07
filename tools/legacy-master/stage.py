#!/usr/bin/env python3
"""Import the pinned official playback dependency closure into a Legacy-owned Android application.
The upstream code is compiled as an Android library, never as the application master.
"""
import argparse
import pathlib
import re
import shutil
import subprocess
import xml.etree.ElementTree as ET
from zipfile import ZipFile

UPSTREAM = "9ba270d600e35585226d672770c7d03aba4baeee"
LEGACY = "981627974a6eae0e2a5d2782982539679d8a6846"
ANDROID = "http://schemas.android.com/apk/res/android"
A = "{" + ANDROID + "}"
SENTINEL = "space.nuvio.hybrid.internal"
NATIVE = ("libmain.so", "libSDL2.so", "libcurl.so", "libjpeg.so", "libwebp.so")

def replace_once(text, old, new):
    if text.count(old) != 1:
        raise ValueError("Expected exactly one pinned source anchor: " + old[:100])
    return text.replace(old, new, 1)

def patch(path, transform):
    path.write_text(transform(path.read_text(encoding="utf-8")), encoding="utf-8")

def require_revision(path, revision):
    actual = subprocess.check_output(["git", "-C", str(path), "rev-parse", "HEAD"], text=True).strip()
    if actual != revision:
        raise ValueError("Unexpected source revision: " + actual)

def stage_resources(source, destination):
    # Known resource types are prefixed so official resources cannot be overridden.
    mapping = {}
    for f in source.rglob("*"):
        if not f.is_file():
            continue
        kind = f.parent.name.split("-")[0]
        if kind == "values":
            for e in ET.parse(f).getroot():
                if "name" in e.attrib:
                    mapping[(e.tag, e.get("name"))] = "hybrid_" + e.get("name")
        else:
            mapping[(kind, f.stem)] = "hybrid_" + f.stem
    def references(text):
        return re.sub(r"@([a-zA-Z_]+)/([A-Za-z0-9_.]+)",
                      lambda m: "@" + m[1] + "/" + mapping.get((m[1], m[2]), m[2]), text)
    for f in source.rglob("*"):
        if not f.is_file():
            continue
        kind = f.parent.name.split("-")[0]
        dst = destination / f.parent.name
        dst.mkdir(parents=True, exist_ok=True)
        if kind == "values":
            root = ET.parse(f).getroot()
            for e in root:
                if "name" in e.attrib:
                    e.set("name", mapping[(e.tag, e.get("name"))])
            out = dst / ("hybrid_" + f.name)
            out.write_text(references(ET.tostring(root, encoding="unicode")), encoding="utf-8")
        else:
            out = dst / (mapping[(kind, f.stem)] + f.suffix)
            if out.exists():
                raise ValueError("Resource collision: " + str(out))
            if f.suffix == ".xml":
                out.write_text(references(f.read_text(encoding="utf-8")), encoding="utf-8")
            else:
                shutil.copy2(f, out)
    return mapping

def stage(legacy, upstream, apk, sdl_java, bridge):
    require_revision(legacy, LEGACY)
    require_revision(upstream, UPSTREAM)
    app = upstream / "app/src/main"
    legacy_main = legacy / "android/app/src/main"
    dst = app / "java/space/nuvio/nativelegacy"
    if dst.exists():
        raise ValueError("Use a clean upstream checkout")
    shutil.copytree(legacy_main / "java/space/nuvio/nativelegacy", dst)
    resources = stage_resources(legacy_main / "res", app / "res")
    for f in dst.rglob("*.kt"):
        def resource_refs(s):
            def rewrite(m):
                key = (m[1], m[2])
                if key not in resources:
                    raise ValueError("Unmapped native UI resource: " + str(key))
                return "com.nuvio.tv.R." + m[1] + "." + resources[key]
            return re.sub(r"(?<![\w.])R\.([a-zA-Z_]+)\.([A-Za-z0-9_]+)", rewrite, s)
        patch(f, resource_refs)
    sdl_dest = app / "java/org/libsdl/app"
    shutil.copytree(sdl_java, sdl_dest)
    patch(sdl_dest / "SDLActivity.java", lambda s: replace_once(
        replace_once(s, 'new Thread(new SDLMain(), "SDLThread")',
                     'new Thread(null, new SDLMain(), "SDLThread", 16L * 1024 * 1024)'),
        "SDLActivity.mSDLThread.join();", "SDLActivity.mSDLThread.join(3000);"))
    with ZipFile(apk) as z:
        names = set(z.namelist())
        for abi in ("arm64-v8a", "armeabi-v7a"):
            for lib in NATIVE:
                entry = f"lib/{abi}/{lib}"
                if entry not in names:
                    raise ValueError("Missing native UI library in original APK: " + entry)
                out = app / "jniLibs" / abi / lib
                if out.exists():
                    raise ValueError("Native library collision: " + str(out))
                out.parent.mkdir(parents=True, exist_ok=True)
                out.write_bytes(z.read(entry))
        for name in names:
            if not name.endswith("/") and name.startswith(("assets/art/", "assets/fonts/", "assets/licencas/")):
                rel = pathlib.PurePosixPath(name)
                if ".." in rel.parts:
                    raise ValueError("Invalid APK asset path")
                out = app.joinpath(*rel.parts)
                if out.exists():
                    raise ValueError("Asset collision: " + str(out))
                out.parent.mkdir(parents=True, exist_ok=True)
                out.write_bytes(z.read(name))
    # The native activity owns all playback requests and waits for any trailer
    # decoder, preparation and network resource release before launching the
    # private official activity. The legacy external-player path is NOT used.
    def legacy_activity(s):
        return replace_once(s,
            'fun abrirExterno(url: String, titulo: String, pacote: String): Boolean = try {',
            '''fun abrirHybrid(url: String, titulo: String, headers: String, contentId: String,
                    contentType: String, videoId: String, context: String): Boolean =
        com.nuvio.tv.HybridPlaybackBridge.launchStructured(
            this, url, titulo, headers, contentId, contentType, videoId, context,
            releaseLegacy = { done -> NvPlayer.quiesceForOfficial(done) })

    fun hybridProgress(): String = com.nuvio.tv.HybridPlaybackBridge.drainProgress()

    fun abrirExterno(url: String, titulo: String, pacote: String): Boolean = try {''')
    patch(dst / "NuvioActivity.kt", legacy_activity)

    def legacy_video(s):
        s = replace_once(s, '    private val pedidos = AtomicInteger()',
            '    private val pedidos = AtomicInteger()\n    @Volatile private var officialOwnsVideo = false')
        s = replace_once(s, '    fun retomarRotaPeloSistema() {',
            '''    fun retomarRotaPeloSistema() {
        officialOwnsVideo = false''')
        s = replace_once(s, '        if (token <= 0 || url.isEmpty() || limitedNext) return',
            '        if (officialOwnsVideo || token <= 0 || url.isEmpty() || limitedNext) return')
        s = replace_once(s, '''                          identidadeCache: CacheProvaP4C.Identidade? = null) {
        if (pedido != pedidos.get()) {''',
            '''                          identidadeCache: CacheProvaP4C.Identidade? = null) {
        if (officialOwnsVideo || pedido != pedidos.get()) {''')
        return replace_once(s, '    @JvmStatic fun parar() {',
            '''    /** The legacy renderer is retained only for trailer/detail compatibility.
     * Cancel queued opens and release all live resources before the official
     * decoder can start. Never block the SDL or Android UI thread. */
    fun quiesceForOfficial(done: (Boolean) -> Unit) {
        officialOwnsVideo = true
        cancelarPreparo(0)
        pedidos.incrementAndGet()
        principal.post {
            pendingAdoptionP6.cancelAll()
            soltarPreparo()
            limparRetido()
            liberar(guardarCache = false)
            CacheMidia.descartar("official VOD owns playback")
            val started = SystemClock.elapsedRealtime()
            val check = object : Runnable {
                override fun run() {
                    if (player == null && preparo == null && liberacoesEmCurso.get() == 0) {
                        Log.i(TAG, "[legacy-master] trailer/preload resources released")
                        done(true)
                    } else if (SystemClock.elapsedRealtime() - started >= 15_000L) {
                        officialOwnsVideo = false
                        Log.w(TAG, "[legacy-master] release barrier timed out")
                        done(false)
                    } else principal.postDelayed(this, 50)
                }
            }
            principal.post(check)
        }
    }
    @JvmStatic fun parar() {''')
    patch(dst / "NvPlayer.kt", legacy_video)

    for name in ("HybridPlaybackBridge.kt", "HybridDirectPlayer.kt", "HybridDpadGestures.kt",
                 "LegacyMasterPlayerActivity.kt"):
        shutil.copy2(bridge.with_name(name), app / "java/com/nuvio/tv" / name)

    # HUD availability and active state default to on, but an explicit user choice wins.
    hud = upstream / "app/src/main/java/com/nuvio/tv/data/local/DeviceLocalPlayerPreferences.kt"
    patch(hud, lambda s: replace_once(
        replace_once(s, "prefs[playerStatsHudButtonEnabledKey] ?: false",
                        "prefs[playerStatsHudButtonEnabledKey] ?: true"),
        "prefs[playerStatsHudActiveKey] ?: false",
        "prefs[playerStatsHudActiveKey] ?: true"))
    defaults = app / "java/com/nuvio/tv/data/local/PlayerSettingsDataStore.kt"
    patch(defaults, lambda s: replace_once(
        replace_once(s, "val outlineEnabled: Boolean = true,", "val outlineEnabled: Boolean = false,"),
        "outlineEnabled = prefs[subtitleOutlineEnabledKey] ?: true,",
        "outlineEnabled = prefs[subtitleOutlineEnabledKey] ?: false,"))
    # Only the two explicit resume/exit hooks may differ from upstream player sources.
    obs = app / "java/com/nuvio/tv/ui/screens/player/PlayerRuntimeControllerObservers.kt"
    patch(obs, lambda s: replace_once(s,
        'internal suspend fun PlayerRuntimeController.loadSavedProgressSuspend(season: Int?, episode: Int?) {',
        '''internal suspend fun PlayerRuntimeController.loadSavedProgressSuspend(season: Int?, episode: Int?) {
    val hybrid = com.nuvio.tv.HybridPlaybackBridge.requestFor(savedStateHandle.get<String>("hybridRequestId"))
    if (hybrid != null) {
        pendingResumeProgress = if (hybrid.resumeMs > 0 || hybrid.resumePct > 0) WatchProgress(
            contentId = hybrid.contentId, contentType = hybrid.contentType, name = hybrid.title,
            poster = null, backdrop = null, logo = null, videoId = hybrid.videoId,
            season = hybrid.season.takeIf { hybrid.episode > 0 },
            episode = hybrid.episode.takeIf { it > 0 }, episodeTitle = null,
            position = hybrid.resumeMs, duration = 0L, lastWatched = 0L,
            progressPercent = hybrid.resumePct.takeIf { it > 0 }?.toFloat()
        ) else null
        return
    }'''))
    vm = app / "java/com/nuvio/tv/ui/screens/player/PlayerViewModel.kt"
    patch(vm, lambda s: replace_once(s,
        '    fun stopAndRelease() {\n        postPlayRecommendationController.stop()',
        '''    fun stopAndRelease() {
        val timeline = playbackTimeline.value
        com.nuvio.tv.HybridPlaybackBridge.sample(
            controller.savedStateHandle.get<String>("hybridRequestId"), timeline.currentPosition,
            timeline.duration, uiState.value.isPlaying, controller.hasRenderedFirstFrame && !timeline.isLive
        )
        postPlayRecommendationController.stop()'''))
    subprocess.run(["git", "-C", str(upstream), "diff", "--exit-code", "--", "app/libs"], check=True)
    changed = subprocess.check_output(["git", "-C", str(upstream), "diff", "--name-only", "--",
                    "app/src/main/java/com/nuvio/tv/ui/screens/player"], text=True).splitlines()
    assert set(changed) == {str(obs.relative_to(upstream)), str(vm.relative_to(upstream))}, changed
    modularize(legacy, upstream)
    print("Legacy is the application module; the pinned official player is an imported Android library.")


def strip_between(s, start, end):
    a = s.index(start)
    b = s.index(end, a)
    return s[:a] + s[b:]

def modularize(legacy, root):
    # Convert the official app's dependency closure into a library. Its source
    # namespace, vendored engine AARs, Kotlin/Compose versions and variant remain
    # identical. The Android application manifest, launcher, resources, native
    # UI and package identity are owned by Legacy.
    lib = root / "official-player"
    (root / "app").rename(lib)
    app = root / "app"
    main = app / "src/main"
    libmain = lib / "src/main"
    main.mkdir(parents=True)
    for rel in ("java/space/nuvio/nativelegacy", "java/org/libsdl/app"):
        dest = main / rel
        dest.parent.mkdir(parents=True, exist_ok=True)
        shutil.move(str(libmain / rel), dest)
    for f in (main / "java/space/nuvio/nativelegacy").rglob("*.kt"):
        patch(f, lambda s: s.replace("com.nuvio.tv.R.", "space.nuvio.nativelegacy.R."))
    for f in list((libmain / "res").rglob("hybrid_*")):
        if f.is_file():
            dest = main / f.relative_to(libmain)
            dest.parent.mkdir(parents=True, exist_ok=True)
            shutil.move(str(f), dest)
    for folder in ("art", "fonts", "licencas"):
        source = libmain / "assets" / folder
        if source.is_dir():
            (main / "assets").mkdir(exist_ok=True)
            shutil.move(str(source), main / "assets" / folder)
    for abi in ("arm64-v8a", "armeabi-v7a"):
        for name in NATIVE:
            rel = pathlib.Path("jniLibs") / abi / name
            dest = main / rel
            dest.parent.mkdir(parents=True, exist_ok=True)
            shutil.move(str(libmain / rel), dest)

    # Legacy's real application manifest: retain original aliases, deep links,
    # permissions and its update provider. Never register the official home.
    ET.register_namespace("android", ANDROID)
    ET.register_namespace("tools", "http://schemas.android.com/tools")
    native_manifest = ET.parse(legacy / "android/app/src/main/AndroidManifest.xml").getroot()
    native_app = native_manifest.find("application")
    for element in native_manifest.iter():
        for key, val in list(element.attrib.items()):
            if val.startswith("@") and "/" in val and not val.startswith("@android:"):
                kind, name = val.split("/", 1)
                element.set(key, kind + "/hybrid_" + name)
    native_app.set(A + "name", "com.nuvio.tv.LegacyMasterApplication")
    native_app.set(A + "label", "Nuvio Legacy Master")
    native_app.set(A + "networkSecurityConfig", "@xml/network_security_config")
    native_app.set(A + "supportsRtl", "true")
    # Android merges providers by class name, not authorities. Keep distinct
    # FileProvider subclasses so the two authorities and their independent
    # path policies survive manifest merging without a tools:replace override.
    native_providers = [node for node in native_app.findall("provider")
                        if node.get(A + "name") == "androidx.core.content.FileProvider"]
    assert len(native_providers) == 1, "Unexpected Legacy FileProvider layout"
    native_provider = native_providers[0]
    assert native_provider.get(A + "authorities") == "${applicationId}.atualizacao"
    native_provider.set(A + "name", "space.nuvio.nativelegacy.LegacyUpdateFileProvider")
    provider_class = main / "java/space/nuvio/nativelegacy/LegacyUpdateFileProvider.kt"
    provider_class.write_text(
        "package space.nuvio.nativelegacy\n\n"
        "class LegacyUpdateFileProvider : androidx.core.content.FileProvider()\n",
        encoding="utf-8")
    (main / "AndroidManifest.xml").write_text(ET.tostring(native_manifest, encoding="unicode"), encoding="utf-8")
    lib_manifest = ET.parse(libmain / "AndroidManifest.xml").getroot()
    lib_app = lib_manifest.find("application")
    for key in list(lib_app.attrib):
        del lib_app.attrib[key]
    for element in list(lib_app):
        if element.tag in ("activity", "activity-alias", "receiver") or (
            element.tag == "service" and element.get(A + "name", "").endswith("TvChannelRefreshJobService")
        ):
            lib_app.remove(element)
    official_providers = [node for node in lib_app.findall("provider")
                          if node.get(A + "name") == "androidx.core.content.FileProvider"]
    assert len(official_providers) == 1
    assert official_providers[0].get(A + "authorities") == "${applicationId}.fileprovider"
    assert native_provider.get(A + "name") != official_providers[0].get(A + "name")
    assert native_provider.get(A + "authorities") != official_providers[0].get(A + "authorities")
    ET.SubElement(lib_app, "activity", {
        A + "name": "com.nuvio.tv.LegacyMasterPlayerActivity",
        A + "exported": "false",
        A + "screenOrientation": "landscape",
        A + "configChanges": "orientation|screenSize|smallestScreenSize|screenLayout|density|uiMode|keyboard|keyboardHidden|navigation|layoutDirection|fontScale|locale|colorMode",
        A + "theme": "@style/Theme.MyApplication",
    })
    (libmain / "AndroidManifest.xml").write_text(ET.tostring(lib_manifest, encoding="unicode"), encoding="utf-8")
    # The optional full-flavor updater belongs to the old upstream application,
    # not to this Legacy package. Do not register its receivers or jobs.
    full_manifest_path = lib / "src/full/AndroidManifest.xml"
    full_manifest = ET.parse(full_manifest_path).getroot()
    for node in list(full_manifest):
        if node.tag in ("uses-permission", "application"):
            full_manifest.remove(node)
    full_manifest_path.write_text(ET.tostring(full_manifest, encoding="unicode"), encoding="utf-8")

    # Hilt application root belongs to Legacy. Keep the upstream shared
    # application helpers in the library (including the HTTP cookie jar).
    base_app = libmain / "java/com/nuvio/tv/NuvioApplication.kt"
    def application_base(s):
        s = replace_once(s, "@HiltAndroidApp\nclass NuvioApplication", "open class NuvioApplication")
        s = replace_once(s, "        MemoryBudget.init(this)\n        super.onCreate()", "        super.onCreate()")
        s = replace_once(s, "        androidTvChannelSyncService.start()\n        serverUserStateProjection.start()", "        // Legacy is the account and home owner; no second startup sync.")
        return s
    patch(base_app, application_base)
    app_class = main / "java/com/nuvio/tv/LegacyMasterApplication.kt"
    app_class.parent.mkdir(parents=True, exist_ok=True)
    app_class.write_text('''package com.nuvio.tv

import dagger.hilt.android.HiltAndroidApp
import com.nuvio.tv.ui.screens.settings.MemoryBudget

@HiltAndroidApp
class LegacyMasterApplication : NuvioApplication() {
    @androidx.annotation.OptIn(androidx.media3.common.util.UnstableApi::class)
    override fun onCreate() {
        MemoryBudget.init(this)
        super.onCreate()
    }
}
''', encoding="utf-8")

    def library_gradle(s):
        s = replace_once(s, "alias(libs.plugins.android.application)", "alias(libs.plugins.android.library)")
        s = replace_once(s, "    alias(libs.plugins.androidx.baselineprofile)\n", "")
        s = replace_once(s, "    alias(libs.plugins.sentry.android.gradle)\n", "")
        s = replace_once(s, '        applicationId = "com.nuvio.tv"', '''        buildConfigField("String", "APPLICATION_ID", "\\"space.nuvio.legacymaster\\"")
        buildConfigField("String", "VERSION_NAME", "\\"1.2.0-beta.5\\"")
        buildConfigField("int", "VERSION_CODE", "1084")''')
        s = strip_between(s, '        create("benchmark") {', "    compileOptions {")
        s = replace_once(s, "    compileOptions {", "    }\n\n    compileOptions {")
        for line in ('        targetSdk = 36\n', '        versionCode = 1084\n',
                     '        versionName = "1.2.0-beta.5"\n', '            applicationId = "com.nuvio.app"\n',
                     '            signingConfig = signingConfigs.getByName("release")\n',
                     '            isDebuggable = parseBooleanProperty(providers.gradleProperty("debuggable").orNull)\n',
                     '            isShrinkResources = true\n'):
            s = replace_once(s, line, "")
        s = strip_between(s, "    signingConfigs {", "    buildTypes {")
        s = replace_once(s, '''            signingConfig = if (useDebugReleaseSigning) {
                signingConfigs.getByName("debug")
            } else {
                signingConfigs.getByName("release")
            }
''', "")
        s = strip_between(s, "androidComponents {", "afterEvaluate {")
        s = strip_between(s, "baselineProfile {", "// Same pinned speech runtime")
        s = replace_once(s, '    baselineProfile(project(":baselineprofile"))\n', "")
        s = replace_once(s, 'buildConfigField("boolean", "FEATURE_IN_APP_UPDATES_ENABLED", "true")',
                            'buildConfigField("boolean", "FEATURE_IN_APP_UPDATES_ENABLED", "false")')
        # App-facing Legacy wrappers need the exact same Media3/Compose
        # classes as the imported library; expose its runtime dependencies.
        s = re.sub(r"(?m)^([ \t]+)implementation\(", r"\1api(", s)
        s = s.replace('"fullImplementation"', '"fullApi"')
        return s
    patch(lib / "build.gradle.kts", library_gradle)
    patch(root / "settings.gradle.kts", lambda s: replace_once(
        replace_once(s, 'rootProject.name = "My Application"', 'rootProject.name = "Nuvio Legacy Master"'),
        'include(":baselineprofile")', 'include(":official-player")'))
    patch(root / "build.gradle.kts", lambda s: replace_once(
        s, "    alias(libs.plugins.android.application) apply false",
        "    alias(libs.plugins.android.application) apply false\n    alias(libs.plugins.android.library) apply false"))
    shutil.copy2(pathlib.Path(__file__).with_name("legacy-app.gradle.kts"), app / "build.gradle.kts")
    # Source-level architecture gate: the dedicated private activity exists,
    # no official home is registered, and native playback is not selectable.
    assert (libmain / "java/com/nuvio/tv/LegacyMasterPlayerActivity.kt").is_file()
    assert "com.android.library" not in (app / "build.gradle.kts").read_text()
    assert "libs.plugins.android.library" in (lib / "build.gradle.kts").read_text()
    assert not any(x.get(A + "name", "").endswith("MainActivity")
                   for x in lib_app.findall("activity"))

if __name__ == "__main__":
    p = argparse.ArgumentParser()
    for name in ("legacy", "upstream", "apk", "sdl_java", "bridge"):
        p.add_argument(name, type=pathlib.Path)
    a = p.parse_args()
    stage(a.legacy, a.upstream, a.apk, a.sdl_java, a.bridge)
