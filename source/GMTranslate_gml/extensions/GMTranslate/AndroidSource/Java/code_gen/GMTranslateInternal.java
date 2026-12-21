package ${YYAndroidPackageName};
import static com.gamemaker.ExtensionCore.ExtBridge.GMTranslateBridge.*;
import java.lang.String;
import java.nio.ByteBuffer;

public class GMTranslateInternal extends RunnerSocial {
    public double __EXT_NATIVE__GMTranslate_invocation_handler(ByteBuffer __ret_buffer, double __ret_buffer_length)
    {
        return __EXT_JNI__GMTranslate_invocation_handler(__ret_buffer, __ret_buffer_length);
    }
    public double __EXT_NATIVE__GMTranslate_queue_buffer(ByteBuffer __arg_buffer, double __arg_buffer_length)
    {
        return __EXT_JNI__GMTranslate_queue_buffer(__arg_buffer, __arg_buffer_length);
    }
    public String __EXT_NATIVE__translate_get_version()
    {
        return __EXT_JNI__translate_get_version();
    }
    public double __EXT_NATIVE__translate_get_support()
    {
        return __EXT_JNI__translate_get_support();
    }
    public String __EXT_NATIVE__translate_get_support_reason()
    {
        return __EXT_JNI__translate_get_support_reason();
    }
    public String __EXT_NATIVE__translate_last_error()
    {
        return __EXT_JNI__translate_last_error();
    }
    public double __EXT_NATIVE__translate_get_stats(ByteBuffer __ret_buffer, double __ret_buffer_length)
    {
        return __EXT_JNI__translate_get_stats(__ret_buffer, __ret_buffer_length);
    }
    public double __EXT_NATIVE__translate_shutdown()
    {
        return __EXT_JNI__translate_shutdown();
    }
    public double __EXT_NATIVE__translate_model_load(ByteBuffer __arg_buffer, double __arg_buffer_length)
    {
        return __EXT_JNI__translate_model_load(__arg_buffer, __arg_buffer_length);
    }
    public double __EXT_NATIVE__translate_model_load_buffer(ByteBuffer __arg_buffer, double __arg_buffer_length)
    {
        return __EXT_JNI__translate_model_load_buffer(__arg_buffer, __arg_buffer_length);
    }
    public double __EXT_NATIVE__translate_model_free(double model)
    {
        return __EXT_JNI__translate_model_free(model);
    }
    public double __EXT_NATIVE__translate_model_get_info(double model, ByteBuffer __ret_buffer, double __ret_buffer_length)
    {
        return __EXT_JNI__translate_model_get_info(model, __ret_buffer, __ret_buffer_length);
    }
    public double __EXT_NATIVE__translate_model_is_ready(double model)
    {
        return __EXT_JNI__translate_model_is_ready(model);
    }
    public double __EXT_NATIVE__translate_get_models(ByteBuffer __ret_buffer, double __ret_buffer_length)
    {
        return __EXT_JNI__translate_get_models(__ret_buffer, __ret_buffer_length);
    }
    public double __EXT_NATIVE__translate_can(String from_language, String to_language)
    {
        return __EXT_JNI__translate_can(from_language, to_language);
    }
    public double __EXT_NATIVE__translate_text(ByteBuffer __arg_buffer, double __arg_buffer_length)
    {
        return __EXT_JNI__translate_text(__arg_buffer, __arg_buffer_length);
    }
    public double __EXT_NATIVE__translate_batch(ByteBuffer __arg_buffer, double __arg_buffer_length)
    {
        return __EXT_JNI__translate_batch(__arg_buffer, __arg_buffer_length);
    }
    public double __EXT_NATIVE__translate_cancel(double job)
    {
        return __EXT_JNI__translate_cancel(job);
    }
    public double __EXT_NATIVE__translate_cancel_all()
    {
        return __EXT_JNI__translate_cancel_all();
    }
    public double __EXT_NATIVE__translate_is_active(double job)
    {
        return __EXT_JNI__translate_is_active(job);
    }
    public double __EXT_NATIVE__translate_set_names(ByteBuffer __arg_buffer, double __arg_buffer_length)
    {
        return __EXT_JNI__translate_set_names(__arg_buffer, __arg_buffer_length);
    }
    public double __EXT_NATIVE__translate_detect(ByteBuffer __arg_buffer, double __arg_buffer_length, ByteBuffer __ret_buffer, double __ret_buffer_length)
    {
        return __EXT_JNI__translate_detect(__arg_buffer, __arg_buffer_length, __ret_buffer, __ret_buffer_length);
    }
    public double __EXT_NATIVE__translate_get_languages(ByteBuffer __ret_buffer, double __ret_buffer_length)
    {
        return __EXT_JNI__translate_get_languages(__ret_buffer, __ret_buffer_length);
    }
    public String __EXT_NATIVE__translate_get_language_name(String code)
    {
        return __EXT_JNI__translate_get_language_name(code);
    }
    public double __EXT_NATIVE__translate_cache_set_limit(double bytes)
    {
        return __EXT_JNI__translate_cache_set_limit(bytes);
    }
    public double __EXT_NATIVE__translate_cache_clear()
    {
        return __EXT_JNI__translate_cache_clear();
    }
}