plugins {
    alias(libs.plugins.agp.app) apply false
    alias(libs.plugins.kotlin) apply false
    alias(libs.plugins.compose.compiler) apply false
}

extra["androidMinSdkVersion"] = 31
extra["androidTargetSdkVersion"] = 37
extra["androidCompileSdkVersion"] = 37
extra["androidCompileSdkVersionMinor"] = 2
extra["androidBuildToolsVersion"] = "37.0.0"
extra["androidCompileNdkVersion"] = libs.versions.ndk.get()
extra["androidSourceCompatibility"] = JavaVersion.VERSION_21
extra["androidTargetCompatibility"] = JavaVersion.VERSION_21
extra["managerVersionCode"] = getVersionCode()
extra["managerVersionName"] = getVersionName()

fun getGitCommitCount(): Int {
    return try {
        val process = Runtime.getRuntime().exec(arrayOf("git", "rev-list", "--count", "HEAD"))
        val out = process.inputStream.bufferedReader().use { it.readText().trim() }
        process.waitFor()
        out.toIntOrNull() ?: 0
    } catch (e: Exception) {
        0
    }
}

fun getGitDescribe(): String {
    return try {
        val process = Runtime.getRuntime().exec(arrayOf("git", "describe", "--tags", "--always"))
        val out = process.inputStream.bufferedReader().use { it.readText().trim() }
        val err = process.errorStream.bufferedReader().use { it.readText().trim() }
        if (out.isBlank() || process.waitFor() != 0) "v0.1.0-local" else out
    } catch (e: Exception) {
        "v0.1.0-local"
    }
}

fun getVersionCode(): Int {
    val commitCount = getGitCommitCount()
    return 30000 + commitCount
}

fun getVersionName(): String {
    val desc = getGitDescribe()
    return if (desc.startsWith("v")) desc else "v0.1.0-" + desc.take(7)
}
