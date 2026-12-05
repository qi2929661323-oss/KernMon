package com.kernmon.manager.magica;

import android.app.ZygotePreload;
import android.content.pm.ApplicationInfo;
import android.util.Log;

import androidx.annotation.NonNull;

import java.io.File;

public class AppZygotePreload implements ZygotePreload {
    public static final String TAG = "KernMonMagica";

    private static native void forkDontCareAndExecKernmond(String kernmondPath, String packageName);

    @Override
    public void doPreload(@NonNull ApplicationInfo appInfo) {
        File f = new File(appInfo.nativeLibraryDir, "libkernmond.so");
        try {
            System.loadLibrary("kernmon");
            Log.d(TAG, "executing magica ...");
            forkDontCareAndExecKernmond(f.getAbsolutePath(), appInfo.packageName);
        } catch (Throwable t) {
            Log.e(TAG, "failed to late load", t);
        }
    }
}
