plugins {
    id("com.android.application")
    id("org.jetbrains.kotlin.android")
}

android {
    namespace = "com.volvision.galvan.recomp"
    compileSdk = 34
    ndkVersion = "26.3.11579264"

    defaultConfig {
        applicationId = project.findProperty("GALVAN_APP_ID")?.toString() ?: "com.galvan.recomp.android"
        minSdk = 29
        targetSdk = 34
        versionCode = 152
        versionName = "12.4.6"
        val updateApi = project.findProperty("GALVAN_UPDATE_API_URL")?.toString() ?: ""
        val updateStore = project.findProperty("GALVAN_UPDATE_STORE_URL")?.toString() ?: ""
        resValue("string", "galvan_update_api", updateApi)
        resValue("string", "galvan_update_store", updateStore)
        ndk {
            abiFilters += listOf("arm64-v8a")
        }
        externalNativeBuild {
            cmake {
                cFlags("-O3")
            }
        }
    }

    packaging {
        jniLibs {
            useLegacyPackaging = true
        }
    }

    buildTypes {
        getByName("debug") {
            signingConfig = signingConfigs.getByName("debug")
        }
    }

    externalNativeBuild {
        cmake {
            path = file("../../CMakeLists.txt")
            version = "3.22.1"
        }
    }

    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }
    kotlinOptions { jvmTarget = "17" }
}

dependencies {
    implementation("org.jetbrains.kotlin:kotlin-stdlib:1.9.24")
}
