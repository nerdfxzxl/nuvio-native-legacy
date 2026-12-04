pluginManagement {
    repositories { google(); mavenCentral(); gradlePluginPortal() }
}
dependencyResolutionManagement {
    repositories {
        google()
        // #152: Maven Central returned 429 for this large runtime JAR during
        // Gradle classpath resolution, before Robolectric's own resolver runs.
        // Route metadata AND artifact to the same mirror; a fallback after
        // mavenCentral cannot reliably recover repository-affinity failures.
        exclusiveContent {
            forRepository {
                maven {
                    name = "RobolectricNativeRuntimeMirror"
                    url = uri("https://maven-central.storage-download.googleapis.com/maven2")
                }
            }
            filter {
                includeModule("org.robolectric", "nativeruntime-dist-compat")
            }
        }
        mavenCentral()
    }
}
rootProject.name = "stream-card-render-test"
