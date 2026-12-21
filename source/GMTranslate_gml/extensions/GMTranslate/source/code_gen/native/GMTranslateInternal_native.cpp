// ##### extgen :: Auto-generated file do not edit!! #####

#include "GMTranslateInternal_native.h"
#include "GMTranslateInternal_exports.h"

using namespace gm_structs;
using namespace gm::wire::codec;

static gm::runtime::DispatchQueue __dispatch_queue;

// Internal function used for fetching dispatched function calls to GML
GMEXPORT double __EXT_NATIVE__GMTranslate_invocation_handler(char* __ret_buffer, double __ret_buffer_length)
{
    gm::byteio::BufferWriter __bw{ __ret_buffer, static_cast<size_t>(__ret_buffer_length) };
    return __dispatch_queue.fetch(__bw);
}

static std::queue<gm::wire::GMBuffer> __buffer_queue;

// Internal function used for queueing buffers to native code
GMEXPORT double __EXT_NATIVE__GMTranslate_queue_buffer(char* __arg_buffer, double __arg_buffer_length)
{
    gm::wire::GMBuffer __buff{__arg_buffer, static_cast<uint64_t>(__arg_buffer_length)};
    __buffer_queue.push(__buff);

    return 1.0;
}

GMEXPORT char* __EXT_NATIVE__translate_get_version()
{
    static std::string __result;
    __result = translate_get_version();
    return (char*)__result.c_str();
}

GMEXPORT double __EXT_NATIVE__translate_get_support()
{
    auto&& __result = translate_get_support();
    return static_cast<double>(__result);
}

GMEXPORT char* __EXT_NATIVE__translate_get_support_reason()
{
    static std::string __result;
    __result = translate_get_support_reason();
    return (char*)__result.c_str();
}

GMEXPORT char* __EXT_NATIVE__translate_last_error()
{
    static std::string __result;
    __result = translate_last_error();
    return (char*)__result.c_str();
}

GMEXPORT double __EXT_NATIVE__translate_get_stats(char* __ret_buffer, double __ret_buffer_length)
{
    auto&& __result = translate_get_stats();
    gm::byteio::BufferWriter __bw{__ret_buffer, static_cast<size_t>(__ret_buffer_length)};

    // return: __result, type: struct TranslateStats
    gm::wire::codec::writeValue(__bw, __result);
    return 0;
}

GMEXPORT double __EXT_NATIVE__translate_shutdown()
{
    auto&& __result = translate_shutdown();
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__translate_model_load(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: path, type: String
    std::string_view path = gm::wire::codec::readValue<std::string_view>(__br);

    // field: callback, type: optional<Function>
    std::optional<gm::wire::GMFunction> callback = std::nullopt;
    if (gm::wire::codec::readValue<bool>(__br))
    {
        callback = gm::wire::codec::readFunction(__br, &__dispatch_queue);
    }

    auto&& __result = translate_model_load(path, callback);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__translate_model_load_buffer(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: model_data, type: Buffer
    gm::wire::GMBuffer model_data = __buffer_queue.front();
    __buffer_queue.pop();

    // field: offset, type: Int32
    std::int32_t offset = gm::wire::codec::readValue<std::int32_t>(__br);

    // field: size, type: Int32
    std::int32_t size = gm::wire::codec::readValue<std::int32_t>(__br);

    // field: callback, type: optional<Function>
    std::optional<gm::wire::GMFunction> callback = std::nullopt;
    if (gm::wire::codec::readValue<bool>(__br))
    {
        callback = gm::wire::codec::readFunction(__br, &__dispatch_queue);
    }

    auto&& __result = translate_model_load_buffer(model_data, offset, size, callback);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__translate_model_free(double model)
{
    auto&& __result = translate_model_free(static_cast<std::int32_t>(model));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__translate_model_get_info(double model, char* __ret_buffer, double __ret_buffer_length)
{
    auto&& __result = translate_model_get_info(static_cast<std::int32_t>(model));
    gm::byteio::BufferWriter __bw{__ret_buffer, static_cast<size_t>(__ret_buffer_length)};

    // return: __result, type: struct TranslateModelInfo
    gm::wire::codec::writeValue(__bw, __result);
    return 0;
}

GMEXPORT double __EXT_NATIVE__translate_model_is_ready(double model)
{
    auto&& __result = translate_model_is_ready(static_cast<std::int32_t>(model));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__translate_get_models(char* __ret_buffer, double __ret_buffer_length)
{
    auto&& __result = translate_get_models();
    gm::byteio::BufferWriter __bw{__ret_buffer, static_cast<size_t>(__ret_buffer_length)};

    // return: __result, type: struct TranslateModels
    gm::wire::codec::writeValue(__bw, __result);
    return 0;
}

GMEXPORT double __EXT_NATIVE__translate_can(char* from_language, char* to_language)
{
    auto&& __result = translate_can(from_language, to_language);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__translate_text(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: text, type: String
    std::string_view text = gm::wire::codec::readValue<std::string_view>(__br);

    // field: from_language, type: String
    std::string_view from_language = gm::wire::codec::readValue<std::string_view>(__br);

    // field: to_language, type: String
    std::string_view to_language = gm::wire::codec::readValue<std::string_view>(__br);

    // field: options, type: optional<struct TranslateOptions>
    std::optional<gm_structs::TranslateOptions> options = gm::wire::codec::readOptional<gm_structs::TranslateOptions>(__br);

    // field: callback, type: optional<Function>
    std::optional<gm::wire::GMFunction> callback = std::nullopt;
    if (gm::wire::codec::readValue<bool>(__br))
    {
        callback = gm::wire::codec::readFunction(__br, &__dispatch_queue);
    }

    auto&& __result = translate_text(text, from_language, to_language, options, callback);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__translate_batch(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: texts, type: String[]
    std::vector<std::string_view> texts = gm::wire::codec::readVector<std::string_view>(__br);

    // field: from_language, type: String
    std::string_view from_language = gm::wire::codec::readValue<std::string_view>(__br);

    // field: to_language, type: String
    std::string_view to_language = gm::wire::codec::readValue<std::string_view>(__br);

    // field: options, type: optional<struct TranslateOptions>
    std::optional<gm_structs::TranslateOptions> options = gm::wire::codec::readOptional<gm_structs::TranslateOptions>(__br);

    // field: callback, type: optional<Function>
    std::optional<gm::wire::GMFunction> callback = std::nullopt;
    if (gm::wire::codec::readValue<bool>(__br))
    {
        callback = gm::wire::codec::readFunction(__br, &__dispatch_queue);
    }

    auto&& __result = translate_batch(texts, from_language, to_language, options, callback);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__translate_cancel(double job)
{
    auto&& __result = translate_cancel(static_cast<std::int32_t>(job));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__translate_cancel_all()
{
    auto&& __result = translate_cancel_all();
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__translate_is_active(double job)
{
    auto&& __result = translate_is_active(static_cast<std::int32_t>(job));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__translate_set_names(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: names, type: String[]
    std::vector<std::string_view> names = gm::wire::codec::readVector<std::string_view>(__br);

    auto&& __result = translate_set_names(names);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__translate_detect(char* __arg_buffer, double __arg_buffer_length, char* __ret_buffer, double __ret_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: text, type: String
    std::string_view text = gm::wire::codec::readValue<std::string_view>(__br);

    // field: likely, type: optional<String[]>
    std::optional<std::vector<std::string_view>> likely = gm::wire::codec::readOptional<std::vector<std::string_view>>(__br);

    auto&& __result = translate_detect(text, likely);
    gm::byteio::BufferWriter __bw{__ret_buffer, static_cast<size_t>(__ret_buffer_length)};

    // return: __result, type: struct TranslateDetection
    gm::wire::codec::writeValue(__bw, __result);
    return 0;
}

GMEXPORT double __EXT_NATIVE__translate_get_languages(char* __ret_buffer, double __ret_buffer_length)
{
    auto&& __result = translate_get_languages();
    gm::byteio::BufferWriter __bw{__ret_buffer, static_cast<size_t>(__ret_buffer_length)};

    // return: __result, type: struct TranslateLanguages
    gm::wire::codec::writeValue(__bw, __result);
    return 0;
}

GMEXPORT char* __EXT_NATIVE__translate_get_language_name(char* code)
{
    static std::string __result;
    __result = translate_get_language_name(code);
    return (char*)__result.c_str();
}

GMEXPORT double __EXT_NATIVE__translate_cache_set_limit(double bytes)
{
    auto&& __result = translate_cache_set_limit(static_cast<double>(bytes));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__translate_cache_clear()
{
    auto&& __result = translate_cache_clear();
    return static_cast<double>(__result);
}

