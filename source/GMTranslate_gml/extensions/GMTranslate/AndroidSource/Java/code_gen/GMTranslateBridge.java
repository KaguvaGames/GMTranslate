package com.gamemaker.ExtensionCore.ExtBridge;
import java.lang.String;
import java.nio.ByteBuffer;
import ${YYAndroidPackageName}.GMExtUtils;

public final class GMTranslateBridge {
    static {
        // this is the extension lib name
        System.loadLibrary("GMTranslate");
        nativeRegister();
    }
    // this registers the native functions on the C++ layer
    private static native void nativeRegister();

    public static String __EXT_JAVA__GetExtensionOption(String extName, String optName)
    {
        return GMExtUtils.GetExtensionOption(extName, optName);
    }

    public static native double __EXT_JNI__GMTranslate_invocation_handler(ByteBuffer __ret_buffer, double __ret_buffer_length);
    public static native double __EXT_JNI__GMTranslate_queue_buffer(ByteBuffer __arg_buffer, double __arg_buffer_length);
    public static native String __EXT_JNI__translate_get_version();
    public static native double __EXT_JNI__translate_get_support();
    public static native String __EXT_JNI__translate_get_support_reason();
    public static native String __EXT_JNI__translate_last_error();
    public static native double __EXT_JNI__translate_get_stats(ByteBuffer __ret_buffer, double __ret_buffer_length);
    public static native double __EXT_JNI__translate_shutdown();
    public static native double __EXT_JNI__translate_model_load(ByteBuffer __arg_buffer, double __arg_buffer_length);
    public static native double __EXT_JNI__translate_model_load_buffer(ByteBuffer __arg_buffer, double __arg_buffer_length);
    public static native double __EXT_JNI__translate_model_free(double model);
    public static native double __EXT_JNI__translate_model_get_info(double model, ByteBuffer __ret_buffer, double __ret_buffer_length);
    public static native double __EXT_JNI__translate_model_is_ready(double model);
    public static native double __EXT_JNI__translate_get_models(ByteBuffer __ret_buffer, double __ret_buffer_length);
    public static native double __EXT_JNI__translate_can(String from_language, String to_language);
    public static native double __EXT_JNI__translate_text(ByteBuffer __arg_buffer, double __arg_buffer_length);
    public static native double __EXT_JNI__translate_batch(ByteBuffer __arg_buffer, double __arg_buffer_length);
    public static native double __EXT_JNI__translate_cancel(double job);
    public static native double __EXT_JNI__translate_cancel_all();
    public static native double __EXT_JNI__translate_is_active(double job);
    public static native double __EXT_JNI__translate_set_names(ByteBuffer __arg_buffer, double __arg_buffer_length);
    public static native double __EXT_JNI__translate_detect(ByteBuffer __arg_buffer, double __arg_buffer_length, ByteBuffer __ret_buffer, double __ret_buffer_length);
    public static native double __EXT_JNI__translate_get_languages(ByteBuffer __ret_buffer, double __ret_buffer_length);
    public static native String __EXT_JNI__translate_get_language_name(String code);
    public static native double __EXT_JNI__translate_cache_set_limit(double bytes);
    public static native double __EXT_JNI__translate_cache_clear();
}