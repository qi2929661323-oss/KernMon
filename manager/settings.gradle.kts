@file:Suppress("UnstableApiUsage")

enableFeaturePreview("TYPESAFE_PROJECT_ACCESSORS")

pluginManagement {
    repositories {
        google {
            content {
                includeGroupByRegex("com\\.android.*")
                includeGroupByRegex("com\\.google.*")
                includeGroupByRegex("androidx.*")
            }
        }
        mavenCentral()
        gradlePluginPortal()
    }

    plugins {
        id("dev.rikka.tools.refine") version "4.4.0"
    }
}

dependencyResolutionManagement {
    repositories {
        google()
        mavenCentral()
        maven("https://jitpack.io")
    }
    versionCatalogs {
        // apiLibs：Stellar API 那套（aidl/api/provider/shared/userservice/shizuku-*）
        create("apiLibs") {
            from(files("yuehong/api/api.versions.toml"))
        }
        // managerLibs：月虹 manager 那套（assistant/ghostlock/ghostkey）
        create("managerLibs") {
            from(files("yuehong/manager.versions.toml"))
        }
        // serverLibs：Stellar 服务端（server 模块自带 catalog）
        create("serverLibs") {
            from(files("yuehong/server/server.versions.toml"))
        }
    }
}

rootProject.name = "KernMon"
include(":app")

// ===== 月虹提权模块 =====
listOf(
    "assistant"     to "yuehong/assistant",
    "server"        to "yuehong/server",
    "api"           to "yuehong/api/api",
    "aidl"          to "yuehong/api/aidl",
    "provider"      to "yuehong/api/provider",
    "shared"        to "yuehong/api/shared",
    "userservice"   to "yuehong/api/userservice",
    "shizuku-aidl"  to "yuehong/shizuku/aidl",
    "shizuku-api"   to "yuehong/shizuku/api",
    "ghostlock-app" to "yuehong/third_party/ghostlock/app",
    "profile-core"  to "yuehong/third_party/ghostlock/profile-core",
    "ghostkey-app"  to "yuehong/third_party/ghostkey/app",
).forEach { (name, path) ->
    include(":$name")
    project(":$name").projectDir = file(path)
}
