package com.android.org.conscrypt;

import java.io.IOException;

import javax.net.ssl.SSLSocket;

/**
 * 编译期 stub。
 *
 * <p>{@code com.android.org.conscrypt.Conscrypt} 是 Android 框架内部的
 * {@code @hide} 类，AGP 9 的 compileSdk 不把它暴露在 android.jar 的编译
 * 接口里，而 AdbPairingClient.kt 需要它来导出 ADB 配对的 TLS keying
 * material。这里只提供编译器需要的签名。
 *
 * <p>运行时不使用这个实现：真实的 Conscrypt 位于 bootclasspath
 * （framework 内部），双亲委派下优先于 APK 内的同名类，所以真正执行的
 * 始终是系统那份。
 */
public final class Conscrypt {
    private Conscrypt() {
    }

    /**
     * 与框架内同名方法签名一致：导出 TLS keying material。
     *
     * @param socket 已完成握手的 TLS socket
     * @param label 导出标签
     * @param context 可选的上下文，可为 null
     * @param length 期望的字节数
     * @return keying material
     * @throws IOException 当底层 SSL 引擎拒绝导出时
     */
    public static byte[] exportKeyingMaterial(
            SSLSocket socket, String label, byte[] context, int length) throws IOException {
        throw new UnsupportedOperationException("compile-time stub, never invoked at runtime");
    }
}
