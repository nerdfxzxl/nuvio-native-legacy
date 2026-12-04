val engineManifest = file("../../tools/android/player2-engine.sha256")
val engineDir = layout.buildDirectory.dir("upstream-engine")
val engineAars = engineManifest.readLines().map { line ->
    engineDir.map { it.file(line.substringAfter("  ")) }
}
val stageEngine = tasks.register<Exec>("stageUpstreamEngine") {
    val script = file("../../tools/android/player2-engine.sh")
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
    add("implementation", files(engineAars).builtBy(stageEngine))
    add("implementation", "com.squareup.okhttp3:okhttp:4.12.0")
    add("implementation", "com.google.guava:guava:33.3.1-android")
    add("implementation", "androidx.annotation:annotation-experimental:1.3.1")
    add("implementation", "androidx.media3:media3-container:1.8.0")
    add("implementation", "androidx.media3:media3-database:1.8.0")
    add("implementation", "androidx.media3:media3-exoplayer-dash:1.8.0")
    add("implementation", "androidx.media3:media3-decoder:1.8.0")
}
