# Protobuf
-shrinkunusedprotofields

# Commons-compress
-dontwarn com.github.luben.zstd.**

# ============================================================
# JNI
# ============================================================
# native 库在 JNI_OnLoad 里用 FindClass + RegisterNatives 按**原始类名**
# 寻找 Java 侧类。release 开了 isMinifyEnabled，R8 一改名，FindClass 就返回
# null，RegisterNatives 直接 abort：
#   "JNI DETECTED ERROR IN APPLICATION: java_class == null"
# 表现就是点提权/越狱瞬间闪退（崩在 libadb.so 的 JNI_OnLoad）。
#
# 下面这条覆盖所有含 native 方法声明的类，连同方法名一起保留 —— 对
# libadb / libkernelsu / libbs / libchid / libghostlock / librext 一视同仁。
-keepclasseswithmembernames class * {
    native <methods>;
}

# 显式钉住几个 JNI 入口，防止 R8 认为"没人用"而整类删掉
-keep class me.weishu.kernelsu.Natives { *; }
-keep class roro.stellar.manager.adb.** { *; }
-keep class com.ghostlock.** { *; }
-keep class com.GhostKey.** { *; }

# 反射 / 序列化用的类也不能改名
-keep class * implements java.io.Serializable { *; }
-keepclassmembers class * {
    @androidx.annotation.Keep *;
}

# ===== Stellar / Shizuku 服务端 =====
# ServerBootstrap 是由 app_process 以类名反射启动的（CLASSPATH=base.apk
# app_process ... roro.stellar.server.bootstrap.ServerBootstrap），R8 在 APK 里
# 看不到任何静态引用，会把整个 :server 模块当成 dead code 裁掉，导致运行期
# ClassNotFoundException 直接 abort。下面整包钉住，不许裁剪、不许改名。
-keep class roro.stellar.server.** { *; }
-keep class roro.stellar.userservice.** { *; }
-keep class roro.stellar.StellarProvider { *; }
-keep class roro.stellar.StellarApiConstants { *; }
-keep class com.stellar.server.** { *; }
-keep class com.stellar.api.** { *; }
-keep class roro.stellar.shizuku.** { *; }
-keep class moe.shizuku.** { *; }
-keep class rikka.rish.** { *; }
-keep class rikka.hidden.** { *; }
-keep class dev.rikka.shizuku.** { *; }
-dontwarn roro.stellar.server.**
-dontwarn moe.shizuku.**
-dontwarn rikka.**
# hidden API stub 现在随 APK 打包（server 用 implementation 引入），常量类必须保留，
# 否则 R8 会把它当 dead code 裁掉，app_process 里又要 ClassNotFoundException。
# hidden-stub 是 compileOnly，不打进 APK，全部按缺失类忽略。
# 绝不能 keep：打进 APK 会让 stub 副本顶掉真实系统类（DdmHandleAppName 等会抛 "STUB"）。
-dontwarn android.app.**
-dontwarn android.content.**
-dontwarn android.ddm.**
-dontwarn android.hardware.**
-dontwarn android.os.**
-dontwarn android.permission.**
-dontwarn android.provider.**
-dontwarn android.util.**
-dontwarn android.view.**
-dontwarn com.android.internal.**
-dontwarn com.android.org.conscrypt.**
-dontwarn refine.**

# stub 里的 @RefineAs 只是编译期记录，运行时不需要 RefineProcessor
-dontwarn dev.rikka.tools.refine.**
