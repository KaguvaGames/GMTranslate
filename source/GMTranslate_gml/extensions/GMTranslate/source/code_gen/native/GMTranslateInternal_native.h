// ##### extgen :: Auto-generated file do not edit!! #####

#pragma once
#include <cstdint>
#include <string_view>
#include <vector>
#include <array>
#include <optional>
#include "core/GMExtWire.h"

namespace gm_consts
{
}


namespace gm_enums
{
    enum class TranslateStatus : std::int32_t
    {
        Ok = 0,
        InvalidHandle = -1,
        InvalidArgument = -2,
        FileNotFound = -3,
        LoadFailed = -4,
        OutOfMemory = -5,
        NotSupported = -6,
        Cancelled = -7,
        Failed = -8,
        NoModel = -9
    };

    enum class TranslateRoute : std::int32_t
    {
        None = 0,
        Direct = 1,
        ViaEnglish = 2,
        Same = 3
    };

}


namespace gm_structs
{
    struct TranslateOptions;
    struct TranslateModelInfo;
    struct TranslateResult;
    struct TranslateGuess;
    struct TranslateLanguage;
    struct TranslateStats;
    struct TranslateModels;
    struct TranslateBatchResult;
    struct TranslateDetection;
    struct TranslateLanguages;

    struct TranslateOptions
    {
        std::optional<std::vector<std::string>> names;
        std::optional<bool> cache;
    };

    struct TranslateModelInfo
    {
        std::int32_t model;
        bool ready;
        std::int32_t status;
        std::string error_message;
        std::string from_language;
        std::string to_language;
        std::string name;
        std::string license;
        std::string source;
        double memory_bytes;
        double load_ms;
    };

    struct TranslateResult
    {
        std::int32_t job;
        std::int32_t status;
        std::string error_message;
        std::string text;
        std::string original;
        std::string from_language;
        std::string to_language;
        double from_probability;
        std::int32_t route;
        bool cached;
        double process_ms;
    };

    struct TranslateGuess
    {
        std::string language;
        std::string name;
        double probability;
    };

    struct TranslateLanguage
    {
        std::string code;
        std::string name;
        std::string own_name;
    };

    struct TranslateStats
    {
        std::int32_t models;
        std::int32_t jobs;
        double model_bytes;
        std::int32_t cache_texts;
        double cache_bytes;
    };

    struct TranslateModels
    {
        std::vector<gm_structs::TranslateModelInfo> models;
    };

    struct TranslateBatchResult
    {
        std::int32_t job;
        std::int32_t status;
        std::string error_message;
        std::vector<gm_structs::TranslateResult> results;
        double process_ms;
    };

    struct TranslateDetection
    {
        std::string language;
        double probability;
        std::vector<gm_structs::TranslateGuess> guesses;
    };

    struct TranslateLanguages
    {
        std::vector<gm_structs::TranslateLanguage> languages;
    };

}

namespace gm::wire::codec
{
    template<>
    inline void writeValue<gm_structs::TranslateOptions>(gm::byteio::IByteWriter& _buf, const gm_structs::TranslateOptions& obj)
    {
        gm::wire::codec::writeValue(_buf, obj.names);
        gm::wire::codec::writeValue(_buf, obj.cache);
    }

    template<>
    inline gm_structs::TranslateOptions readValue<gm_structs::TranslateOptions>(gm::byteio::BufferReader& _buf)
    {
        gm_structs::TranslateOptions obj;
        obj.names = gm::wire::codec::readOptional<std::vector<std::string>>(_buf);
        obj.cache = gm::wire::codec::readOptional<bool>(_buf);
        return obj;
    }

    template<>
    inline void writeValue<gm_structs::TranslateModelInfo>(gm::byteio::IByteWriter& _buf, const gm_structs::TranslateModelInfo& obj)
    {
        gm::wire::codec::writeValue(_buf, obj.model);
        gm::wire::codec::writeValue(_buf, obj.ready);
        gm::wire::codec::writeValue(_buf, obj.status);
        gm::wire::codec::writeValue(_buf, obj.error_message);
        gm::wire::codec::writeValue(_buf, obj.from_language);
        gm::wire::codec::writeValue(_buf, obj.to_language);
        gm::wire::codec::writeValue(_buf, obj.name);
        gm::wire::codec::writeValue(_buf, obj.license);
        gm::wire::codec::writeValue(_buf, obj.source);
        gm::wire::codec::writeValue(_buf, obj.memory_bytes);
        gm::wire::codec::writeValue(_buf, obj.load_ms);
    }

    template<>
    inline gm_structs::TranslateModelInfo readValue<gm_structs::TranslateModelInfo>(gm::byteio::BufferReader& _buf)
    {
        gm_structs::TranslateModelInfo obj;
        obj.model = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.ready = gm::wire::codec::readValue<bool>(_buf);
        obj.status = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.error_message = gm::wire::codec::readValue<std::string>(_buf);
        obj.from_language = gm::wire::codec::readValue<std::string>(_buf);
        obj.to_language = gm::wire::codec::readValue<std::string>(_buf);
        obj.name = gm::wire::codec::readValue<std::string>(_buf);
        obj.license = gm::wire::codec::readValue<std::string>(_buf);
        obj.source = gm::wire::codec::readValue<std::string>(_buf);
        obj.memory_bytes = gm::wire::codec::readValue<double>(_buf);
        obj.load_ms = gm::wire::codec::readValue<double>(_buf);
        return obj;
    }

    template<>
    inline void writeValue<gm_structs::TranslateResult>(gm::byteio::IByteWriter& _buf, const gm_structs::TranslateResult& obj)
    {
        gm::wire::codec::writeValue(_buf, obj.job);
        gm::wire::codec::writeValue(_buf, obj.status);
        gm::wire::codec::writeValue(_buf, obj.error_message);
        gm::wire::codec::writeValue(_buf, obj.text);
        gm::wire::codec::writeValue(_buf, obj.original);
        gm::wire::codec::writeValue(_buf, obj.from_language);
        gm::wire::codec::writeValue(_buf, obj.to_language);
        gm::wire::codec::writeValue(_buf, obj.from_probability);
        gm::wire::codec::writeValue(_buf, obj.route);
        gm::wire::codec::writeValue(_buf, obj.cached);
        gm::wire::codec::writeValue(_buf, obj.process_ms);
    }

    template<>
    inline gm_structs::TranslateResult readValue<gm_structs::TranslateResult>(gm::byteio::BufferReader& _buf)
    {
        gm_structs::TranslateResult obj;
        obj.job = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.status = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.error_message = gm::wire::codec::readValue<std::string>(_buf);
        obj.text = gm::wire::codec::readValue<std::string>(_buf);
        obj.original = gm::wire::codec::readValue<std::string>(_buf);
        obj.from_language = gm::wire::codec::readValue<std::string>(_buf);
        obj.to_language = gm::wire::codec::readValue<std::string>(_buf);
        obj.from_probability = gm::wire::codec::readValue<double>(_buf);
        obj.route = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.cached = gm::wire::codec::readValue<bool>(_buf);
        obj.process_ms = gm::wire::codec::readValue<double>(_buf);
        return obj;
    }

    template<>
    inline void writeValue<gm_structs::TranslateGuess>(gm::byteio::IByteWriter& _buf, const gm_structs::TranslateGuess& obj)
    {
        gm::wire::codec::writeValue(_buf, obj.language);
        gm::wire::codec::writeValue(_buf, obj.name);
        gm::wire::codec::writeValue(_buf, obj.probability);
    }

    template<>
    inline gm_structs::TranslateGuess readValue<gm_structs::TranslateGuess>(gm::byteio::BufferReader& _buf)
    {
        gm_structs::TranslateGuess obj;
        obj.language = gm::wire::codec::readValue<std::string>(_buf);
        obj.name = gm::wire::codec::readValue<std::string>(_buf);
        obj.probability = gm::wire::codec::readValue<double>(_buf);
        return obj;
    }

    template<>
    inline void writeValue<gm_structs::TranslateLanguage>(gm::byteio::IByteWriter& _buf, const gm_structs::TranslateLanguage& obj)
    {
        gm::wire::codec::writeValue(_buf, obj.code);
        gm::wire::codec::writeValue(_buf, obj.name);
        gm::wire::codec::writeValue(_buf, obj.own_name);
    }

    template<>
    inline gm_structs::TranslateLanguage readValue<gm_structs::TranslateLanguage>(gm::byteio::BufferReader& _buf)
    {
        gm_structs::TranslateLanguage obj;
        obj.code = gm::wire::codec::readValue<std::string>(_buf);
        obj.name = gm::wire::codec::readValue<std::string>(_buf);
        obj.own_name = gm::wire::codec::readValue<std::string>(_buf);
        return obj;
    }

    template<>
    inline void writeValue<gm_structs::TranslateStats>(gm::byteio::IByteWriter& _buf, const gm_structs::TranslateStats& obj)
    {
        gm::wire::codec::writeValue(_buf, obj.models);
        gm::wire::codec::writeValue(_buf, obj.jobs);
        gm::wire::codec::writeValue(_buf, obj.model_bytes);
        gm::wire::codec::writeValue(_buf, obj.cache_texts);
        gm::wire::codec::writeValue(_buf, obj.cache_bytes);
    }

    template<>
    inline gm_structs::TranslateStats readValue<gm_structs::TranslateStats>(gm::byteio::BufferReader& _buf)
    {
        gm_structs::TranslateStats obj;
        obj.models = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.jobs = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.model_bytes = gm::wire::codec::readValue<double>(_buf);
        obj.cache_texts = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.cache_bytes = gm::wire::codec::readValue<double>(_buf);
        return obj;
    }

    template<>
    inline void writeValue<gm_structs::TranslateModels>(gm::byteio::IByteWriter& _buf, const gm_structs::TranslateModels& obj)
    {
        gm::wire::codec::writeValue(_buf, obj.models);
    }

    template<>
    inline gm_structs::TranslateModels readValue<gm_structs::TranslateModels>(gm::byteio::BufferReader& _buf)
    {
        gm_structs::TranslateModels obj;
        obj.models = gm::wire::codec::readVector<gm_structs::TranslateModelInfo>(_buf);
        return obj;
    }

    template<>
    inline void writeValue<gm_structs::TranslateBatchResult>(gm::byteio::IByteWriter& _buf, const gm_structs::TranslateBatchResult& obj)
    {
        gm::wire::codec::writeValue(_buf, obj.job);
        gm::wire::codec::writeValue(_buf, obj.status);
        gm::wire::codec::writeValue(_buf, obj.error_message);
        gm::wire::codec::writeValue(_buf, obj.results);
        gm::wire::codec::writeValue(_buf, obj.process_ms);
    }

    template<>
    inline gm_structs::TranslateBatchResult readValue<gm_structs::TranslateBatchResult>(gm::byteio::BufferReader& _buf)
    {
        gm_structs::TranslateBatchResult obj;
        obj.job = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.status = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.error_message = gm::wire::codec::readValue<std::string>(_buf);
        obj.results = gm::wire::codec::readVector<gm_structs::TranslateResult>(_buf);
        obj.process_ms = gm::wire::codec::readValue<double>(_buf);
        return obj;
    }

    template<>
    inline void writeValue<gm_structs::TranslateDetection>(gm::byteio::IByteWriter& _buf, const gm_structs::TranslateDetection& obj)
    {
        gm::wire::codec::writeValue(_buf, obj.language);
        gm::wire::codec::writeValue(_buf, obj.probability);
        gm::wire::codec::writeValue(_buf, obj.guesses);
    }

    template<>
    inline gm_structs::TranslateDetection readValue<gm_structs::TranslateDetection>(gm::byteio::BufferReader& _buf)
    {
        gm_structs::TranslateDetection obj;
        obj.language = gm::wire::codec::readValue<std::string>(_buf);
        obj.probability = gm::wire::codec::readValue<double>(_buf);
        obj.guesses = gm::wire::codec::readVector<gm_structs::TranslateGuess>(_buf);
        return obj;
    }

    template<>
    inline void writeValue<gm_structs::TranslateLanguages>(gm::byteio::IByteWriter& _buf, const gm_structs::TranslateLanguages& obj)
    {
        gm::wire::codec::writeValue(_buf, obj.languages);
    }

    template<>
    inline gm_structs::TranslateLanguages readValue<gm_structs::TranslateLanguages>(gm::byteio::BufferReader& _buf)
    {
        gm_structs::TranslateLanguages obj;
        obj.languages = gm::wire::codec::readVector<gm_structs::TranslateLanguage>(_buf);
        return obj;
    }

}

namespace gm::wire::details
{
    template<>
    struct gm_struct_traits<gm_structs::TranslateOptions>
    {
        static constexpr bool is_gm_struct = true;
        static constexpr std::uint32_t codec_id = 0;
    };

    template<>
    struct gm_struct_traits<gm_structs::TranslateModelInfo>
    {
        static constexpr bool is_gm_struct = true;
        static constexpr std::uint32_t codec_id = 1;
    };

    template<>
    struct gm_struct_traits<gm_structs::TranslateResult>
    {
        static constexpr bool is_gm_struct = true;
        static constexpr std::uint32_t codec_id = 2;
    };

    template<>
    struct gm_struct_traits<gm_structs::TranslateGuess>
    {
        static constexpr bool is_gm_struct = true;
        static constexpr std::uint32_t codec_id = 3;
    };

    template<>
    struct gm_struct_traits<gm_structs::TranslateLanguage>
    {
        static constexpr bool is_gm_struct = true;
        static constexpr std::uint32_t codec_id = 4;
    };

    template<>
    struct gm_struct_traits<gm_structs::TranslateStats>
    {
        static constexpr bool is_gm_struct = true;
        static constexpr std::uint32_t codec_id = 5;
    };

    template<>
    struct gm_struct_traits<gm_structs::TranslateModels>
    {
        static constexpr bool is_gm_struct = true;
        static constexpr std::uint32_t codec_id = 6;
    };

    template<>
    struct gm_struct_traits<gm_structs::TranslateBatchResult>
    {
        static constexpr bool is_gm_struct = true;
        static constexpr std::uint32_t codec_id = 7;
    };

    template<>
    struct gm_struct_traits<gm_structs::TranslateDetection>
    {
        static constexpr bool is_gm_struct = true;
        static constexpr std::uint32_t codec_id = 8;
    };

    template<>
    struct gm_struct_traits<gm_structs::TranslateLanguages>
    {
        static constexpr bool is_gm_struct = true;
        static constexpr std::uint32_t codec_id = 9;
    };

}

std::string translate_get_version();
std::int32_t translate_get_support();
std::string translate_get_support_reason();
std::string translate_last_error();
gm_structs::TranslateStats translate_get_stats();
std::int32_t translate_shutdown();
std::int32_t translate_model_load(std::string_view path, const std::optional<gm::wire::GMFunction>& callback);
std::int32_t translate_model_load_buffer(gm::wire::GMBuffer model_data, std::int32_t offset, std::int32_t size, const std::optional<gm::wire::GMFunction>& callback);
std::int32_t translate_model_free(std::int32_t model);
gm_structs::TranslateModelInfo translate_model_get_info(std::int32_t model);
bool translate_model_is_ready(std::int32_t model);
gm_structs::TranslateModels translate_get_models();
std::int32_t translate_can(std::string_view from_language, std::string_view to_language);
std::int32_t translate_text(std::string_view text, std::string_view from_language, std::string_view to_language, const std::optional<gm_structs::TranslateOptions>& options, const std::optional<gm::wire::GMFunction>& callback);
std::int32_t translate_batch(const std::vector<std::string_view>& texts, std::string_view from_language, std::string_view to_language, const std::optional<gm_structs::TranslateOptions>& options, const std::optional<gm::wire::GMFunction>& callback);
std::int32_t translate_cancel(std::int32_t job);
std::int32_t translate_cancel_all();
bool translate_is_active(std::int32_t job);
std::int32_t translate_set_names(const std::vector<std::string_view>& names);
gm_structs::TranslateDetection translate_detect(std::string_view text, const std::optional<std::vector<std::string_view>>& likely);
gm_structs::TranslateLanguages translate_get_languages();
std::string translate_get_language_name(std::string_view code);
std::int32_t translate_cache_set_limit(double bytes);
std::int32_t translate_cache_clear();
