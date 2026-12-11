plugins {
    id("com.android.application") version "8.9.0"
    id("org.jetbrains.kotlin.android") version "2.1.0"
    id("org.jetbrains.kotlin.plugin.compose") version "2.1.0"
}

android {
    namespace = "com.technocraft27.obsphone"
    compileSdk = 35
    ndkVersion = "27.2.12479018"

    defaultConfig {
        applicationId = "com.technocraft27.obsphone"
        // 23 = Android 6.0. The preview path only needs EGL + GLES3, so older
        // test devices can install it; the Phase 2 engine build will raise this
        // to 26 for AAudio once libobs is in.
        minSdk = 23
        targetSdk = 35
        versionCode = 6
        versionName = "0.3.5"

        ndk {
            // Some 2016-2018 devices — including the Samsung J7 Prime — run a
            // 32-bit userspace on a 64-bit chip, so ship both.
            abiFilters += listOf("arm64-v8a", "armeabi-v7a")
        }

        externalNativeBuild {
            cmake {
                arguments += listOf(
                    "-DOBS_MOBILE_ANDROID=ON",
                    "-DOBS_MOBILE_HOST=OFF",
                    "-DOBS_MOBILE_TESTS=OFF"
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
