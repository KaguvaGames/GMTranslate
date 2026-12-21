package com.gamemaker.translate;

import android.content.Context;
import android.content.res.AssetManager;

// Gives the C++ side the app's included files and its folder (src/native/tl_files.cpp)
public final class GMTranslateEngine {
    private static native void nativeAttach(AssetManager assets, String folder);

    public static void attach(Context c) {
        if (c == null) return;
        System.loadLibrary("GMTranslate");
        Context app = c.getApplicationContext();
        nativeAttach(app.getAssets(), app.getFilesDir().getAbsolutePath());
    }
}
