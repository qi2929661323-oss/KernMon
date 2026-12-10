package roro.stellar.manager.shizuku

import android.content.Context
import android.util.Log
import com.topjohnwu.superuser.Shell

/**
 * Stellar 服务端启动器（Shizuku 兼容层的实际宿主）。
 *
 * 月虹原版用 native 引导器 libstellar.so 拉起 server，而本工程没有那份 so。
 * 实测可行的等价方案是直接用 app_process 加载本 APK 的 dex：
 *
 *   LD_LIBRARY_PATH=/system/lib64:/system_ext/lib64 \
 *   CLASSPATH=<base.apk> app_process /system/bin \
 *     --nice-name=stellar_server roro.stellar.server.bootstrap.ServerBootstrap
 *
 * ServerBootstrap.main() 会 Looper.prepareMainLooper() 并进入 Looper.loop() 常驻，
 * 随后 StellarService 构造时通过 StellarManagerProvider(.yuehong) 把 IStellarService
 * binder 推回本进程；Shizuku 兼容 binder 走 .yuehong.shizuku 后缀同步投递。
 */
object StellarServerLauncher {

    private const val TAG = "StellarServerLauncher"

    private const val SERVER_CLASS = "roro.stellar.server.bootstrap.ServerBootstrap"
    private const val SERVER_PROCESS_NAME = "stellar_server"

    /** 所有 app_process 起法共用的环境前缀：缺 libz.so 时 app_process 直接 link 失败。 */
    private const val ENV_PREFIX = "LD_LIBRARY_PATH=/system/lib64:/system_ext/lib64"

    /** server 的 stdout/stderr 落盘位置，abort 时这是唯一线索。 */
    const val SERVER_LOG = "/data/local/tmp/stellar_server.log"

    fun buildCommand(context: Context): String {
        val apk = context.applicationInfo.sourceDir
        return "$ENV_PREFIX CLASSPATH=$apk app_process /system/bin " +
            "--nice-name=$SERVER_PROCESS_NAME $SERVER_CLASS"
    }

    /** 当前 shell 的 uid；非 0 说明 libsu 没拿到 root，后续 app_process 必然失败。 */
    private fun currentUid(): Int = runCatching {
        Shell.cmd("id -u").exec().out.firstOrNull()?.trim()?.toIntOrNull()
    }.getOrNull() ?: -1

    /** server 是否已在跑（按 --nice-name 精确匹配，避免误判同名前缀进程）。 */
    fun isRunning(): Boolean = runCatching {
        val result = Shell.cmd("ps -A -o NAME 2>/dev/null | grep -x $SERVER_PROCESS_NAME").exec()
        result.out.any { it.trim() == SERVER_PROCESS_NAME }
    }.getOrElse { false }

    /**
     * 以 root 拉起 server。已起则不重复启动。
     * @return true 表示调用后 server 处于运行状态
     */
    fun start(context: Context): Boolean {
        val uid = currentUid()
        if (uid != 0) {
            Log.e(TAG, "shell 不是 root（id -u = $uid），无法拉起 server")
            return false
        }
        if (isRunning()) {
            Log.i(TAG, "stellar_server 已在运行，跳过")
            return true
        }
        // setsid 让 server 脱离当前 su shell 的会话，shell 退出不会连带回收；
        // 输出重定向到日志文件而不是 /dev/null，否则 abort 时无从查起。
        val command = "(setsid ${buildCommand(context)} > $SERVER_LOG 2>&1 &)"
        Log.i(TAG, "启动 stellar_server: $command")
        val result = runCatching { Shell.cmd(command).exec() }.getOrNull()
        if (result == null) {
            Log.e(TAG, "启动异常：无法执行 shell 命令")
            return false
        }
        if (!result.isSuccess) {
            Log.e(TAG, "启动返回非零: ${result.code} ${result.err.joinToString("\n")}")
        }
        // 给 app_process 一点时间完成 dex 加载与 Looper 建立
        repeat(10) {
            Thread.sleep(300)
            if (isRunning()) return true
        }
        return isRunning()
    }

    fun stop() {
        runCatching {
            Shell.cmd("pkill -f $SERVER_CLASS").exec()
        }.onFailure { Log.w(TAG, "停止失败", it) }
    }

    /** 读回 server 的启动日志，用于定位 abort / ClassNotFoundException。 */
    fun readLog(lines: Int = 60): String = runCatching {
        Shell.cmd("tail -n $lines $SERVER_LOG 2>/dev/null").exec()
            .out.joinToString("\n")
    }.getOrElse { "" }
}
