package roro.stellar.manager

import roro.stellar.StellarProvider

/**
 * Stellar Binder 接收端。
 *
 * 父类 [StellarProvider] 处理 `METHOD_SEND_BINDER` / `METHOD_GET_BINDER`：
 * 服务端（shell 进程里 LD_PRELOAD 的提权模块）通过 ContentProvider 的 call()
 * 把 IStellarService 的 Binder 推过来，父类收到后调用
 * `Stellar.onBinderReceived(binder, packageName)`。
 *
 * 没有这个 provider，Stellar.binder 永远是 null，pingBinder() 永远 false，
 * 无线调试卡片就会一直显示「未就绪」。配置类方法（loadConfig/saveConfig 等）
 * 在 KernMon 里不参与提权流程，直接交给父类处理即可。
 */
class StellarManagerProvider : StellarProvider()
