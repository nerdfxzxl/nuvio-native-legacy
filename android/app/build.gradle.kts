plugins {
    id("com.android.application")
    id("org.jetbrains.kotlin.android")
    id("org.jetbrains.kotlin.plugin.compose")
}

// Tudo que vem de fora do projeto entra por propriedade (-P) que o
// tools/android.sh passa; os padroes servem para abrir no Android Studio.
val lite = (findProperty("nuvio.apkLite") as String?) == "1"
if (lite) layout.buildDirectory.set(file("build-lite"))
val raiz = rootProject.projectDir.parentFile                         // raiz do repo
val cache = file(System.getProperty("user.home") + "/.cache/nuvio-android")
val sdlSrc = (findProperty("nuvio.sdlSrc") as String?) ?: "$cache/src"
val estagio = (findProperty("nuvio.estagio") as String?) ?: "${raiz}/build/android"
val ffmpegAar = (findProperty("nuvio.ffmpegAar") as String?)?.let { file(it) }
require(ffmpegAar == null || ffmpegAar.isFile) {
    "nuvio.ffmpegAar must point to an existing AAR"
}

// Android Studio and test-only Gradle entry points use the same pinned decoder.
val localDecoder = layout.buildDirectory.file("decoder/nuvio-ffmpeg.aar")
val prepareDecoder = tasks.register<Exec>("preparePlaybackDecoder") {
    val script = File(raiz, "tools/android/ffmpeg-android.sh")
    inputs.file(script)
    outputs.file(localDecoder)
    commandLine("bash", script, localDecoder.get().asFile)
}

// Versao: fonte unica e deploy/app/appinfo.json (mesma do env.sh).
val versao = Regex("\"version\"\\s*:\\s*\"([^\"]+)\"")
    .find(File(raiz, "deploy/app/appinfo.json").readText())!!.groupValues[1]
val (vx, vy, vz) = versao.split(".").map { it.toInt() }

android {
    namespace = "space.nuvio.nativelegacy"
    compileSdk = 35
    ndkVersion = "27.2.12479018"

    defaultConfig {
        applicationId = "space.nuvio.nativelegacy"
        minSdk = 24
        targetSdk = 35
        versionCode = vx * 10000 + vy * 100 + vz
        versionName = versao
        ndk { if (!lite) abiFilters += listOf("arm64-v8a", "armeabi-v7a") }
        externalNativeBuild {
            cmake {
                arguments += listOf(
                    "-DNV_APK_LITE=${if (lite) "ON" else "OFF"}",
                    "-DANDROID_STL=c++_static",  // hidapi do SDL (hid.cpp) e C++
                    "-DNUVIO_RAIZ=$raiz",
                    "-DNUVIO_SDL_SRC=$sdlSrc",
                    "-DNUVIO_ENV_CMAKE=$estagio/nuvio-env.cmake",
                    "-DNUVIO_P2P_MOTOR=${(findProperty("nuvio.p2pMotor") as String?) ?: ""}",
                    "-DNUVIO_RUST_MKVCORE=${(findProperty("nuvio.rustMkvcore") as String?) ?: ""}",
                )
                arguments += "-DANDROID_SUPPORT_FLEXIBLE_PAGE_SIZES=ON"
            }
        }
    }

    splits {
        abi {
            isEnable = lite
            reset()
            include("armeabi-v7a", "arm64-v8a")
            isUniversalApk = false
        }
    }

    externalNativeBuild {
        cmake {
            path = file("src/main/cpp/CMakeLists.txt")
            version = "3.22.1"
            if (lite) buildStagingDirectory = file(".cxx-lite")
        }
    }

    // Assinatura de release so existe com keystore no ambiente; sem ela o
    // assembleRelease nem e chamado (tools/android.sh).
    val ks = System.getenv("NUVIO_KEYSTORE")
    // Only CI test APKs use this long-lived debug identity, supplied via
    // GitHub Actions secret, never committed as a key in the source tree.
    val ciDebugKey = System.getenv("NUVIO_DEBUG_KEYSTORE")?.takeIf { it.isNotBlank() }
    signingConfigs {
        if (ciDebugKey != null) create("ciDebug") {
            storeFile = file(ciDebugKey)
            storePassword = "android"
            keyAlias = "nuvio-debug"
            keyPassword = "android"
        }
        if (ks != null) create("release") {
            storeFile = file(ks)
            storePassword = System.getenv("NUVIO_KEYSTORE_PASS")
            keyAlias = System.getenv("NUVIO_KEY_ALIAS")
            keyPassword = System.getenv("NUVIO_KEY_PASS")
        }
    }
    buildTypes {
        debug {
            // Nunca substituir a instalacao de producao durante diagnosticos.
            applicationIdSuffix = ".strictdebug"
            versionNameSuffix = "-strictdebug"
            if (ciDebugKey != null) signingConfig = signingConfigs.getByName("ciDebug")
        }
        release {
            isMinifyEnabled = false
            if (ks != null) signingConfig = signingConfigs.getByName("release")
        }
    }

    // O nucleo abre libcurl.so/libjpeg.so por dlopen: precisam estar em
    // lib/<abi>/ ja extraidas (extractNativeLibs), nao dentro do APK.
    packaging { jniLibs { useLegacyPackaging = true } }
    // Arte e fontes ja vem comprimidas/pequenas; sem recompressao de png/ttf.
    androidResources { noCompress += listOf("png", "jpg", "webp", "ttf", "json") }

    sourceSets["main"].apply {
        java.srcDir("build/sdl-java")                 // classes org.libsdl.app copiadas do SDL
        assets.srcDir("$estagio/assets")              // art/ e fonts/ (tools/android.sh)
        jniLibs.srcDir("$estagio/jnilibs")            // libcurl.so/libjpeg.so, se existirem
    }
    buildFeatures { compose = true }

    compileOptions {
        isCoreLibraryDesugaringEnabled = true
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }
    kotlinOptions { jvmTarget = "17" }
    testOptions { unitTests.isReturnDefaultValues = true }
}

// Copia as classes Java do SDL no build (nada de copia grande no git).
val copiaSdlJava = tasks.register<Copy>("copiaSdlJava") {
    from("$sdlSrc/SDL2-2.30.9/android-project/app/src/main/java/org/libsdl/app")
    into("build/sdl-java/org/libsdl/app")
    // PILHA DE 16 MB PARA O main() DO NUCLEO. O SDL cria o SDLThread com a
    // pilha padrao da JVM (~1 MB); o nucleo foi escrito para os 8 MB do fio
    // principal da LG e do .tpk (tpk.c), e o guia estourou a pilha com 900
    // canais numa copia local (SIGSEGV em guia.c, TCL, 30/09/2026).
    // JOIN COM PRAZO (#266). O onDestroy do SDL espera o main() do C sem
    // limite, no fio da interface; com o C preso o app nem saia ("so
    // reiniciando a TV"). 3 s e depois segue: o NuvioActivity mata o processo
    // ao sair.
    filter { linha: String ->
        linha.replace("new Thread(new SDLMain(), \"SDLThread\")",
                      "new Thread(null, new SDLMain(), \"SDLThread\", 16L * 1024 * 1024)")
             .replace("SDLActivity.mSDLThread.join();", "SDLActivity.mSDLThread.join(3000);")
    }
}
tasks.named("preBuild") { dependsOn(copiaSdlJava) }

val engineManifest = File(raiz, "tools/android/player2-engine.sha256")
val engineDir = layout.buildDirectory.dir("upstream-engine")
val engineAars = engineManifest.readLines().map { line ->
    engineDir.map { it.file(line.substringAfter("  ")) }
}
val stageEngine = tasks.register<Exec>("stageUpstreamEngine") {
    val script = File(raiz, "tools/android/player2-engine.sh")
    inputs.files(script, engineManifest)
    outputs.files(engineAars)
    commandLine("bash", script, engineDir.get().asFile)
}
configurations.configureEach {
    for (module in listOf("common", "datasource", "datasource-okhttp", "exoplayer", "exoplayer-hls", "extractor")) {
        exclude(group = "androidx.media3", module = "media3-$module")
    }
}

dependencies {
    // Jetpack Compose TV selector overlay (kept above the existing SDL surface).
    implementation(platform("androidx.compose:compose-bom:2024.12.01"))
    implementation("androidx.compose.ui:ui")
    implementation("androidx.compose.foundation:foundation")
    implementation("androidx.compose.material3:material3")
    implementation("androidx.tv:tv-material:1.0.0")
    implementation("androidx.activity:activity-compose:1.9.3")
    implementation("androidx.lifecycle:lifecycle-runtime-ktx:2.8.7")
    implementation("androidx.lifecycle:lifecycle-viewmodel:2.8.7")
    implementation("androidx.savedstate:savedstate:1.2.1")
    implementation("io.coil-kt:coil-compose:2.7.0")

    coreLibraryDesugaring("com.android.tools:desugar_jdk_libs:2.1.4")
    implementation(files(engineAars).builtBy(stageEngine))
    implementation("com.squareup.okhttp3:okhttp:4.12.0")
    implementation("com.google.guava:guava:33.3.1-android")
    implementation("androidx.annotation:annotation-experimental:1.3.1")
    implementation("androidx.media3:media3-container:1.8.0")
    implementation("androidx.media3:media3-database:1.8.0")
    implementation("androidx.media3:media3-exoplayer-dash:1.8.0")
    implementation(if (ffmpegAar != null) files(ffmpegAar) else files(localDecoder).builtBy(prepareDecoder))
    implementation("androidx.media3:media3-decoder:1.8.0")
    implementation("androidx.core:core-ktx:1.13.1")
    testImplementation("junit:junit:4.13.2")
}

