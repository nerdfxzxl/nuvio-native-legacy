plugins {
    alias(libs.plugins.android.application)
    alias(libs.plugins.kotlin.android)
    alias(libs.plugins.kotlin.compose)
    alias(libs.plugins.hilt)
    alias(libs.plugins.ksp)
}

android {
    namespace = "space.nuvio.nativelegacy"
    compileSdk = 36
    defaultConfig {
        applicationId = "space.nuvio.legacymaster"
        minSdk = 24
        targetSdk = 36
        versionCode = 1
        versionName = "1.0-legacy-master-experiment"
        ndk { abiFilters += listOf("armeabi-v7a", "arm64-v8a") }
    }
    flavorDimensions += "distribution"
    productFlavors {
        create("full") { dimension = "distribution" }
    }
    signingConfigs {
        create("ci") {
            storeFile = file(requireNotNull(System.getenv("NUVIO_RELEASE_STORE_FILE")))
            keyAlias = requireNotNull(System.getenv("NUVIO_RELEASE_KEY_ALIAS"))
            storePassword = requireNotNull(System.getenv("NUVIO_RELEASE_STORE_PASSWORD"))
            keyPassword = requireNotNull(System.getenv("NUVIO_RELEASE_KEY_PASSWORD"))
        }
    }
    buildTypes {
        debug { signingConfig = signingConfigs.getByName("ci") }
    }
    buildFeatures { compose = true; buildConfig = true }
    compileOptions {
        isCoreLibraryDesugaringEnabled = true
        sourceCompatibility = JavaVersion.VERSION_11
        targetCompatibility = JavaVersion.VERSION_11
    }
    kotlin {
        compilerOptions { jvmTarget.set(org.jetbrains.kotlin.gradle.dsl.JvmTarget.JVM_11) }
    }
    packaging {
        jniLibs {
            useLegacyPackaging = true
            keepDebugSymbols += listOf("**/libmain.so", "**/libSDL2.so", "**/libcurl.so", "**/libjpeg.so", "**/libwebp.so", "**/libnuvio_usenet.so")
            excludes += listOf("**/x86/*.so", "**/x86_64/*.so", "lib/*/libsherpa-onnx-c-api.so", "lib/*/libsherpa-onnx-cxx-api.so")
            pickFirsts += listOf("lib/*/libc++_shared.so", "lib/*/libavcodec.so",
                "lib/*/libavdevice.so", "lib/*/libavfilter.so", "lib/*/libavformat.so",
                "lib/*/libavutil.so", "lib/*/libswscale.so", "lib/*/libswresample.so")
        }
    }
    androidResources { noCompress += listOf("png", "jpg", "webp", "ttf", "json") }
}

// Only the imported official module supplies the forked Media3 engine.
// Do not add Legacy's original local decoder AAR or stock duplicate classes.
configurations.all {
    for (name in listOf("media3-exoplayer", "media3-common", "media3-datasource",
        "media3-datasource-okhttp", "media3-exoplayer-hls", "media3-extractor")) {
        exclude(group = "androidx.media3", module = name)
    }
}
dependencies {
    implementation(project(":official-player"))
    implementation(platform("androidx.compose:compose-bom:2026.05.01"))
    implementation("io.coil-kt:coil-compose:2.7.0")
    implementation(libs.hilt.android)
    ksp(libs.hilt.compiler)
    coreLibraryDesugaring("com.android.tools:desugar_jdk_libs:2.1.4")
}
