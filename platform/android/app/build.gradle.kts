plugins {
    id("com.android.application") version "8.9.0"
    id("org.jetbrains.kotlin.android") version "2.1.0"
    id("org.jetbrains.kotlin.plugin.compose") version "2.1.0"
}

// TEST-ONLY RTMPS switch, OFF by default: pass
// -PobsRtmpsTestInsecure=true to relax certificate verification for a
// local self-signed test server. Never enable for a shipped build.
val obsRtmpsTestInsecureRaw = project.findProperty("obsRtmpsTestInsecure")?.toString()
val obsRtmpsTestInsecure =
    obsRtmpsTestInsecureRaw == "true" || obsRtmpsTestInsecureRaw == "1"

android {
    namespace = "com.technocraft27.obsphone"
    compileSdk = 35
    ndkVersion = "27.2.12479018"

    defaultConfig {
        applicationId = "com.technocraft27.obsphone"
        // 29 = Android 10. Bionic grows timespec_get() and a few C11/posix
        // pieces libobs uses at 29, and AAudio (the microphone path) needs 26.
        // The J7 Prime (API 27) is already deferred as the 32-bit reference
        // device, so the engine build's floor follows libobs.
        minSdk = 29
        targetSdk = 35
        versionCode = 12
        versionName = "0.4.2"

        ndk {
            // Some 2016-2018 devices — including the Samsung J7 Prime — run a
            // 32-bit userspace on a 64-bit chip, so ship both.
            abiFilters += listOf("arm64-v8a", "armeabi-v7a", "x86_64")
        }

        externalNativeBuild {
            cmake {
                arguments += listOf(
                    "-DOBS_MOBILE_ANDROID=ON",
                    "-DOBS_MOBILE_HOST=OFF",
                    "-DOBS_MOBILE_TESTS=OFF",
                    "-DOBS_RTMPS_TEST_INSECURE=${if (obsRtmpsTestInsecure) "ON" else "OFF"}"
                )
            }
        }
    }

    externalNativeBuild {
        cmake {
            // platform/android/app -> platform/android -> platform -> repo root
            path = file("../../../CMakeLists.txt")
            version = "3.31.6"
        }
    }

    buildFeatures {
        compose = true
    }

    sourceSets {
        getByName("main") {
            // libobs reads its effects from disk during obs_reset_video().
            // Pack them as assets; MainActivity copies them into filesDir and
            // registers that directory with obs_add_data_path().
            assets.srcDirs("../../../third_party/obs-studio/libobs/data", "src/main/assets")
        }
    }

    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }

    kotlinOptions {
        jvmTarget = "17"
    }

    buildTypes {
        release {
            isMinifyEnabled = false
        }
    }
}

dependencies {
    implementation("androidx.core:core-ktx:1.15.0")
    implementation("androidx.activity:activity-compose:1.10.0")
    implementation(platform("androidx.compose:compose-bom:2025.01.00"))
    implementation("androidx.compose.ui:ui")
    implementation("androidx.compose.material3:material3")
}
