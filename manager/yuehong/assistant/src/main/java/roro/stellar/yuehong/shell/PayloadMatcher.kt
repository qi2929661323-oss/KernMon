package roro.stellar.yuehong.shell

import android.os.Build
import java.util.Locale

/**
 * 按本机特征给内置载荷打分排序。
 *
 * catalog 的 119 条载荷覆盖 vivo / 三星 / Pixel / OPPO / realme / 小米 / Redmi，
 * 但原先是按 JSON 里的书写顺序直接罗列的——vivo 排在最前面。用户（包括我们自己
 * 调试时）随手点第一条，就等于拿 iQOO 的载荷往别的机器上套，必然失败。
 *
 * 这里不改动载荷本身，也不替用户做决定，只做两件事：
 *  1. 把明显不适合本机的载荷沉到列表后面；
 *  2. 把最可能适配的顶上来并标出理由，让「用户自己选」这个前提真正可用。
 *
 * 判定依据全部来自 payload 已有的字段（vendor / models / kernelVersion /
 * kernelUnknown / library 文件名），不引入任何写死的机型白名单，换任何手机
 * 都只是拿到不同的排序结果。
 */
object PayloadMatcher {

    /** 达到这个分数才在 UI 上标「推荐」。 */
    private const val RECOMMEND_THRESHOLD = 55

    data class Ranked(
        val payload: BundledPayload,
        val score: Int,
        val reason: String,
    ) {
        val recommended: Boolean get() = score >= RECOMMEND_THRESHOLD
    }

    data class DeviceProfile(
        val manufacturer: String,
        val brand: String,
        val model: String,
        val device: String,
        val product: String,
        val board: String,
        val hardware: String,
        val soc: String,
        val marketName: String,
        val kernelVersion: String,
    ) {
        /** 本机所有可用于比对的标识，全部小写。 */
        val tokens: List<String> = listOf(
            manufacturer, brand, model, device, product, board, hardware, soc, marketName,
        ).map { it.lowercase(Locale.ROOT).trim() }.filter { it.isNotEmpty() }

        /** 内核主次版本，如 5.10。匹配不到返回 null。 */
        val kernelMajorMinor: String? =
            Regex("^(\\d+\\.\\d+)").find(kernelVersion.trim())?.groupValues?.get(1)
    }

    fun profileOf(): DeviceProfile = DeviceProfile(
        manufacturer = Build.MANUFACTURER.orEmpty(),
        brand = Build.BRAND.orEmpty(),
        model = Build.MODEL.orEmpty(),
        device = Build.DEVICE.orEmpty(),
        product = Build.PRODUCT.orEmpty(),
        board = Build.BOARD.orEmpty(),
        hardware = Build.HARDWARE.orEmpty(),
        soc = if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.S) Build.SOC_MODEL.orEmpty() else "",
        marketName = readSystemProperty("ro.product.marketname")
            .ifBlank { readSystemProperty("ro.product.odm.marketname") },
        kernelVersion = System.getProperty("os.version").orEmpty(),
    )

    fun rank(payloads: List<BundledPayload>, profile: DeviceProfile = profileOf()): List<Ranked> =
        payloads.map { payload -> score(payload, profile) }
            .sortedWith(
                compareByDescending<Ranked> { it.score }
                    .thenBy { payloads.indexOf(it.payload) },
            )

    private fun score(payload: BundledPayload, profile: DeviceProfile): Ranked {
        var score = 0
        val notes = mutableListOf<String>()

        // 0) 内置 KernelSnitch 通用引擎：靠页碰撞暴力定位内核，不绑定机型或内核版本，
        //    是 catalog 没收录的设备唯一能走的路，必须先于厂商判定给足权重。
        val universal = payload.library == ALL_IN_ONE_LIBRARY
        if (universal) {
            score += 60
            notes += "内置内核探测引擎（不限机型）"
        }

        // 1) 厂商
        val vendor = payload.vendor.lowercase(Locale.ROOT).trim()
        when {
            universal -> Unit
            vendor.isEmpty() -> Unit
            vendor == "other" -> {
                score += 8
                notes += "通用"
            }
            vendorMatches(vendor, profile) -> {
                score += 35
                notes += "厂商 $vendor"
            }
            else -> {
                score -= 55
                notes += "仅适用 $vendor"
            }
        }

        // 2) 机型
        val modelHit = payload.models.firstOrNull { matchesModel(it, profile) }
        if (modelHit != null) {
            score += 55
            notes += "机型 $modelHit"
        }

        // 3) SoC / 平台代号（从文件名里提取 sm####/mt####）
        val socCode = socCodeOf(payload.library)
        if (socCode != null) {
            val hit = profile.tokens.any { it == socCode || it.contains(socCode) }
            when {
                hit -> {
                    score += 45
                    notes += "平台 $socCode"
                }
                // 文件名里写明了别的 SoC，那就是明确的"不适用"
                else -> {
                    score -= 30
                    notes += "需 $socCode 平台"
                }
            }
        }

        // 4) 内核版本
        val kv = payload.kernelVersion
        val local = profile.kernelMajorMinor
        when {
            kv != null && local != null && kv.startsWith(local) -> {
                score += 40
                notes += "内核 $kv"
            }
            kv != null && local != null -> {
                score -= 35
                notes += "需内核 $kv，本机 $local"
            }
            kv != null -> notes += "需内核 $kv"
            payload.kernelUnknown -> notes += "不限内核"
        }

        return Ranked(payload, score, notes.joinToString(" · ").ifBlank { "无匹配信息" })
    }

    private const val ALL_IN_ONE_LIBRARY = "libbs.so"

    private fun vendorMatches(vendor: String, profile: DeviceProfile): Boolean {
        val aliases = when (vendor) {
            "xiaomi" -> listOf("xiaomi", "redmi", "poco")
            "vivo" -> listOf("vivo", "iqoo")
            "oppo" -> listOf("oppo", "realme", "oneplus")
            "realme" -> listOf("realme", "oppo")
            "samsung" -> listOf("samsung")
            "google" -> listOf("google")
            else -> listOf(vendor)
        }
        return profile.tokens.any { token -> aliases.any { alias -> token.contains(alias) } }
    }

    /** models 里的一条描述是否指向本机。 */
    private fun matchesModel(model: String, profile: DeviceProfile): Boolean {
        val needle = model.lowercase(Locale.ROOT).trim()
        if (needle.isEmpty()) return false
        return profile.tokens.any { token ->
            token.length >= 4 && (token.contains(needle) || needle.contains(token))
        }
    }

    /** 从 library 名里取出 SoC 代号，如 libksu_mi_sm8550_a.so -> sm8550。 */
    private fun socCodeOf(library: String): String? =
        Regex("((?:sm|mt)\\d{4,5})").find(library.lowercase(Locale.ROOT))?.groupValues?.get(1)

    private fun readSystemProperty(key: String): String = runCatching {
        val clazz = Class.forName("android.os.SystemProperties")
        val get = clazz.getMethod("get", String::class.java)
        (get.invoke(null, key) as? String).orEmpty()
    }.getOrDefault("")
}
