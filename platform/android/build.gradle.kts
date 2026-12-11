// Root build file. Module-level plugin versions stay in app/build.gradle.kts so
// the module is self-describing; this file only exists so Gradle and Android
// Studio have a standard project root at platform/android.
tasks.register("clean", Delete::class) {
    delete(rootProject.layout.buildDirectory)
}
