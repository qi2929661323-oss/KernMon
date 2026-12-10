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
