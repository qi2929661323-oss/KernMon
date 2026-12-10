package roro.stellar.manager.util

import java.io.File
import java.net.Inet4Address
import java.net.NetworkInterface

/**
 * 设备环境探测工具。
 *
 * <p>{@code android.os.SystemProperties} 是框架内部的 {@code @hide} API，
 * AGP 9 的 compileSdk 不把它暴露在编译接口里；而 {@code android.os} 属于
 * bootclasspath 保留包，不能自己写同名类去顶替。这里统一走反射调用：
 * 方法在系统里是 public static，只是没进 SDK stub。
 */
object EnvironmentUtils {

    /** 取当前活动网卡（wlan*）的 IPv4 地址，取不到返回 null。 */
    fun getWifiIpAddress(): String? =
        NetworkInterface.getNetworkInterfaces()?.asSequence()
            ?.filter { it.name.startsWith("wlan") && it.isUp && !it.isLoopback }
            ?.flatMap { it.inetAddresses.asSequence() }
            ?.firstOrNull { !it.isLoopbackAddress && it is Inet4Address }
            ?.hostAddress

    /** PATH 里能找到 su 就认为有 root 环境。 */
    fun isRooted(): Boolean =
        System.getenv("PATH")?.split(File.pathSeparatorChar)?.any { File("$it/su").exists() } == true

    /** 读取 adb 的 TCP 端口：先看运行的 service.adb.tcp.port，再退回持久化配置。 */
    fun getAdbTcpPort(): Int {
        val active = getSystemPropertyInt("service.adb.tcp.port", -1)
        if (active != -1) return active
        return getSystemPropertyInt("persist.adb.tcp.port", -1)
    }

    private fun getSystemPropertyInt(key: String, defaultValue: Int): Int = try {
        val clazz = Class.forName("android.os.SystemProperties")
        val method = clazz.getMethod("getInt", String::class.java, Int::class.javaPrimitiveType)
        method.invoke(null, key, defaultValue) as Int
    } catch (_: Throwable) {
        defaultValue
    }
}
