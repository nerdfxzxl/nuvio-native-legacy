#!/usr/bin/env python3
"""Stage the pinned native UI into a disposable, clean upstream checkout.

The native UI is rebuilt from pinned APK 158 source with a structured playback contract. The staged hybrid uses its exact verified native binaries.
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
    # Keep the old native ABI intact. Only its existing external-player hook
    # is redirected to the official Activity within the SAME APK.
    def legacy_activity(s):
        s = replace_once(s,
            '}.distinctBy { it.first }.sortedBy { it.second.lowercase() }\n            .joinToString("\\n")',
            '}.distinctBy { it.first }.sortedBy { it.second.lowercase() }\n'
            '            .plus("space.nuvio.hybrid.internal" to "Player 2 (NuvioTV)")\n'
            '            .joinToString("\\n")')
        s = replace_once(s,
            'fun abrirExterno(url: String, titulo: String, pacote: String): Boolean = try {\n'
            '        val i = Intent(Intent.ACTION_VIEW).setDataAndType(Uri.parse(url), "video/*")',
            'fun abrirExterno(url: String, titulo: String, pacote: String): Boolean = try {\n'
            '        if (pacote == "space.nuvio.hybrid.internal") {\n'
            '            com.nuvio.tv.HybridPlaybackBridge.launch(this, url, titulo)\n'
            '        } else {\n'
            '        val i = Intent(Intent.ACTION_VIEW).setDataAndType(Uri.parse(url), "video/*")')
        s = replace_once(s,
            'if (pacote.isNotEmpty()) i.setPackage(pacote)\n        startActivity(i)\n        true\n    } catch (e: Exception) { false }',
            'if (pacote.isNotEmpty()) i.setPackage(pacote)\n        startActivity(i)\n        true\n        }\n    } catch (e: Exception) { false }')
        return replace_once(s,
            'fun abrirExterno(url: String, titulo: String, pacote: String): Boolean = try {',
            '''fun abrirHybrid(url: String, titulo: String, headers: String, contentId: String,
                    contentType: String, videoId: String, context: String): Boolean =
        com.nuvio.tv.HybridPlaybackBridge.launchStructured(this, url, titulo, headers, contentId, contentType, videoId, context)

    fun hybridProgress(): String = com.nuvio.tv.HybridPlaybackBridge.drainProgress()

    fun abrirExterno(url: String, titulo: String, pacote: String): Boolean = try {''')
    patch(dst / "NuvioActivity.kt", legacy_activity)
    shutil.copy2(bridge, app / "java/com/nuvio/tv/HybridPlaybackBridge.kt")
    shutil.copy2(bridge.with_name("HybridDirectPlayer.kt"), app / "java/com/nuvio/tv/HybridDirectPlayer.kt")
    shutil.copy2(bridge.with_name("HybridDpadGestures.kt"), app / "java/com/nuvio/tv/HybridDpadGestures.kt")
    def upstream_activity(s):
        s = replace_once(s, '    override fun dispatchKeyEvent(event: KeyEvent): Boolean {',
            '''    private val hybridDpad by lazy {
        HybridDpadGestures(this) { event -> dispatchKeyEvent(event) }
    }

    override fun dispatchTouchEvent(event: android.view.MotionEvent): Boolean {
        if (hybridDpad.handle(event)) {
            onUserInteraction()
            return true
        }
        return super.dispatchTouchEvent(event)
    }

    override fun onWindowFocusChanged(hasFocus: Boolean) {
        super.onWindowFocusChanged(hasFocus)
        if (!hasFocus) hybridDpad.cancel()
    }

    override fun dispatchKeyEvent(event: KeyEvent): Boolean {''')
        s = replace_once(s, '    override fun onDestroy() {\n        super.onDestroy()',
            '    override fun onDestroy() {\n        if (hybridPlaybackOwned) HybridPlaybackBridge.finish(pendingHybridLaunch.value?.id)\n        super.onDestroy()')
        s = replace_once(s, '    override fun onPause() {\n        super.onPause()',
            '    override fun onPause() {\n        hybridDpad.cancel()\n        super.onPause()')
        s = replace_once(s,
            'private val pendingLaunchIntent = MutableStateFlow<Intent?>(null)',
            '''private val pendingLaunchIntent = MutableStateFlow<Intent?>(null)
    private val pendingHybridLaunch = MutableStateFlow<HybridPlaybackBridge.Request?>(null)
    private var hybridPlaybackOwned = false

    private fun captureHybridLaunch(intent: Intent?) {
        HybridPlaybackBridge.take(intent)?.let {
            hybridPlaybackOwned = true
            pendingHybridLaunch.value = it
        }
    }

    internal fun finishHybridPlayback(): Boolean {
        if (!hybridPlaybackOwned) return false
        HybridPlaybackBridge.finish(pendingHybridLaunch.value?.id)
        finish()
        return true
    }''')
        if s.count("captureDeepLinkIntent(intent)") != 2:
            raise ValueError("Unexpected upstream Intent handlers")
        s = s.replace("captureDeepLinkIntent(intent)", "captureHybridLaunch(intent)\n        captureDeepLinkIntent(intent)")
        s = replace_once(s,
            '                    if (!surfaceContentReady) {',
            '''                    val directRequest by pendingHybridLaunch.collectAsState()
                    if (hybridPlaybackOwned) {
                        startupDestination = StartupDestination.Content
                        directRequest?.let { request ->
                            key(request.id) {
                                HybridDirectPlayer(request) { finishHybridPlayback() }
                            }
                        }
                    } else if (!surfaceContentReady) {''')
        return s
    patch(app / "java/com/nuvio/tv/MainActivity.kt", upstream_activity)
    patch(app / "java/com/nuvio/tv/ui/navigation/NuvioNavHost.kt", lambda s: replace_once(
        s, "onBackPress = { currentVideoId, currentSeason, currentEpisode, autoPlayEnabled, playbackCompleted ->",
        "onBackPress = hybridBack@{ currentVideoId, currentSeason, currentEpisode, autoPlayEnabled, playbackCompleted ->\n"
        "                    if (com.nuvio.tv.HybridPlaybackBridge.finishIfOwned(context)) return@hybridBack"))
    # Keep all existing upstream player dependencies. New package prevents the
    # proof of concept from overwriting either installed production application.
    gradle = upstream / "app/build.gradle.kts"
    def gradle_patch(s):
        s = replace_once(s,
            'variant.applicationId.set(if (isPlaystore) "com.nuvio.appdebug" else "com.nuviodebug.com")',
            'variant.applicationId.set(if (isPlaystore) "com.nuvio.appdebug" else "com.nuvio.hybridpoc")')
        s = replace_once(s, 'buildConfigField("boolean", "FEATURE_IN_APP_UPDATES_ENABLED", "true")',
            'buildConfigField("boolean", "FEATURE_IN_APP_UPDATES_ENABLED", "false")')
        # Produce one APK from a filtered native model, not a split-universal
        # output (which may include every ABI from transitive AARs).
        s = replace_once(s, 'isEnable = !buildingAppBundle', 'isEnable = false')
        s = replace_once(s, '        minSdk = 24',
            '        ndk { abiFilters += listOf("armeabi-v7a", "arm64-v8a") }\n'
            '        minSdk = 24')
        # ABI split selection does not filter the universal APK's merged JNI payload.
        # Filter packaging itself, and prevent AGP from re-stripping the already
        # packaged Legacy binaries: the verifier requires their exact bytes.
        s = replace_once(s, 'keepDebugSymbols += "**/libnuvio_usenet.so"',
            'keepDebugSymbols += "**/libnuvio_usenet.so"\n'
            '            excludes += listOf("**/x86/*.so", "**/x86_64/*.so")\n'
            '            keepDebugSymbols += listOf('
            + ", ".join('"**/' + lib + '"' for lib in NATIVE) + ')')
        return replace_once(s, 'implementation(libs.coil.compose)',
            'implementation(libs.coil.compose)\n    implementation("io.coil-kt:coil-compose:2.7.0")')
    patch(gradle, gradle_patch)
    # Expose exactly one launcher on TVs that group Activities by package.
    # The official Activity remains available through the internal handoff.
    legacy_manifest = ET.parse(legacy_main / "AndroidManifest.xml").getroot()
    original = next(x for x in legacy_manifest.find("application").findall("activity")
                    if x.get(A + "name") == ".NuvioActivity")
    activity = ET.Element("activity", dict(original.attrib))
    activity.set(A + "name", "space.nuvio.nativelegacy.NuvioActivity")
    activity.set(A + "label", "Nuvio Hybrid")
    activity.set(A + "theme", "@style/hybrid_Tema.Nuvio")
    activity.set(A + "banner", "@drawable/hybrid_banner")
    activity.set(A + "icon", "@mipmap/hybrid_ic_launcher")
    intent_filter = ET.SubElement(activity, "intent-filter")
    ET.SubElement(intent_filter, "action", {A + "name": "android.intent.action.MAIN"})
    for category in ("android.intent.category.LAUNCHER", "android.intent.category.LEANBACK_LAUNCHER"):
        ET.SubElement(intent_filter, "category", {A + "name": category})
    ET.register_namespace("android", ANDROID)
    manifest = app / "AndroidManifest.xml"
    def hybrid_manifest(s):
        ET.register_namespace("tools", "http://schemas.android.com/tools")
        root = ET.fromstring(s)
        application = root.find("application")
        application.set(A + "label", "Nuvio Hybrid")
        application.set(A + "icon", "@mipmap/hybrid_ic_launcher")
        application.set(A + "banner", "@drawable/hybrid_banner")
        launcher_categories = {
            "android.intent.category.LAUNCHER", "android.intent.category.LEANBACK_LAUNCHER"
        }
        for component in application:
            if component.tag not in ("activity", "activity-alias"):
                continue
            for filt in list(component.findall("intent-filter")):
                if any(c.get(A + "name") in launcher_categories for c in filt.findall("category")):
                    component.remove(filt)
        application.append(activity)
        return ET.tostring(root, encoding="unicode")
    patch(manifest, hybrid_manifest)
    # HUD availability and active state default to on, but an explicit user choice wins.
    hud = upstream / "app/src/main/java/com/nuvio/tv/data/local/DeviceLocalPlayerPreferences.kt"
    patch(hud, lambda s: replace_once(
        replace_once(s, "prefs[playerStatsHudButtonEnabledKey] ?: false",
                        "prefs[playerStatsHudButtonEnabledKey] ?: true"),
        "prefs[playerStatsHudActiveKey] ?: false",
        "prefs[playerStatsHudActiveKey] ?: true"))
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
    print("Staged rebuilt Legacy UI and structured direct player; upstream engine AARs unchanged.")

if __name__ == "__main__":
    p = argparse.ArgumentParser()
    for name in ("legacy", "upstream", "apk", "sdl_java", "bridge"):
        p.add_argument(name, type=pathlib.Path)
    a = p.parse_args()
    stage(a.legacy, a.upstream, a.apk, a.sdl_java, a.bridge)
