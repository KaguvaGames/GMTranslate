// GMTranslate: the GML functions of spec.gmidl on top of core/tl_front. The same file on every platform, HTML5 included.
#include "GMTranslate_native.h"

#include "core/tl_detect.h"
#include "core/tl_front.h"
#include "core/tl_lang.h"
#include "core/tl_text.h"

using gm::wire::GMBuffer;
using gm::wire::GMFunction;
using namespace tl;

namespace
{
    constexpr const char* kVersion = "1.0.0";

    gm_structs::TranslateModelInfo describe(const ModelState& s)
    {
        gm_structs::TranslateModelInfo o{};
        o.model = s.model;
        o.ready = s.ready;
        o.status = s.status;
        o.error_message = s.error;
        o.from_language = s.facts.from;
        o.to_language = s.facts.to;
        o.name = s.facts.name;
        o.license = s.facts.license;
        o.source = s.facts.source;
        o.memory_bytes = s.facts.bytes;
        o.load_ms = s.facts.load_ms;
        return o;
    }
    gm_structs::TranslateResult describe(std::int32_t job, const Text& t)
    {
        gm_structs::TranslateResult o{};
        o.job = job;
        o.status = t.status;
        o.error_message = t.error;
        o.text = t.text;
        o.original = t.original;
        o.from_language = t.from == "auto" ? "" : t.from;
        o.to_language = t.to;
        o.from_probability = static_cast<double>(t.from_p);
        o.route = t.route;
        o.cached = t.cached;
        o.process_ms = t.ms;
        return o;
    }
    ModelCallback model_callback(const std::optional<GMFunction>& f)
    {
        if (!f) return nullptr;
        return [f = *f](const ModelState& s) { f.call(describe(s)); };
    }
    struct Options
    {
        std::vector<std::string> names;
        bool cache = true;
    };
    // extgen may give a list of string or of string_view
    template<class List> std::vector<std::string> strings(const List& in)
    {
        std::vector<std::string> out;
        out.reserve(in.size());
        for (const auto& s : in) out.push_back(clean_utf8(s));
        return out;
    }
    Options read(const std::optional<gm_structs::TranslateOptions>& in)
    {
        Options o;
        if (!in) return o;
        if (in->names) o.names = strings(*in->names);
        o.cache = in->cache.value_or(true);
        return o;
    }
}

// ---- library ------------------------------------------------------------------------------------------------------------

std::string translate_get_version() { return kVersion; }
std::int32_t translate_get_support() { return backend::support_problem().empty() ? Ok : NotSupported; }
std::string translate_get_support_reason() { return backend::support_problem(); }
std::string translate_last_error() { return front::last_error(); }

gm_structs::TranslateStats translate_get_stats()
{
    const Counts c = front::counts();
    gm_structs::TranslateStats o{};
    o.models = c.models;
    o.jobs = c.jobs;
    o.model_bytes = c.model_bytes;
    o.cache_texts = c.cached;
    o.cache_bytes = c.cache_bytes;
    return o;
}

std::int32_t translate_shutdown()
{
    front::shutdown();
    return Ok;
}

// ---- models -------------------------------------------------------------------------------------------------------------

std::int32_t translate_model_load(std::string_view path, const std::optional<GMFunction>& callback)
{
    if (path.empty()) return front::fail(InvalidArgument, "the file name is empty");
    return front::load(clean_utf8(path), "", model_callback(callback));
}

std::int32_t translate_model_load_buffer(GMBuffer model_data, std::int32_t offset, std::int32_t size, const std::optional<GMFunction>& callback)
{
    const std::uint64_t have = model_data.data() ? model_data.length() : 0;
    if (offset < 0 || size <= 0 || static_cast<std::uint64_t>(offset) + static_cast<std::uint64_t>(size) > have)
        return front::fail(InvalidArgument, std::to_string(size) + " bytes at offset " + std::to_string(offset) + " are not inside the buffer of " + std::to_string(have));
    return front::load("", std::string(reinterpret_cast<const char*>(model_data.data()) + offset, static_cast<std::size_t>(size)), model_callback(callback));
}

std::int32_t translate_model_free(std::int32_t model) { return front::release(model); }

gm_structs::TranslateModelInfo translate_model_get_info(std::int32_t model)
{
    ModelState s;
    (void)front::state(model, s);
    return describe(s);
}

bool translate_model_is_ready(std::int32_t model)
{
    ModelState s;
    return front::state(model, s) && s.ready;
}

gm_structs::TranslateModels translate_get_models()
{
    gm_structs::TranslateModels o{};
    for (const ModelState& s : front::models()) o.models.push_back(describe(s));
    return o;
}

std::int32_t translate_can(std::string_view from_language, std::string_view to_language) { return front::can(std::string(from_language), std::string(to_language)); }

// ---- translating --------------------------------------------------------------------------------------------------------

std::int32_t translate_text(std::string_view text, std::string_view from_language, std::string_view to_language, const std::optional<gm_structs::TranslateOptions>& options, const std::optional<GMFunction>& callback)
{
    Options o = read(options);
    JobCallback done;
    if (callback) done = [callback = *callback](const JobResult& r) {
        gm_structs::TranslateResult x = describe(r.job, r.texts[0]);
        x.status = r.status;
        x.error_message = r.error;
        callback.call(x);
    };
    return front::translate({clean_utf8(text)}, std::string(from_language), std::string(to_language), std::move(o.names), o.cache, true, std::move(done));
}

std::int32_t translate_batch(const std::vector<std::string_view>& texts, std::string_view from_language, std::string_view to_language, const std::optional<gm_structs::TranslateOptions>& options, const std::optional<GMFunction>& callback)
{
    Options o = read(options);
    JobCallback done;
    if (callback) done = [callback = *callback](const JobResult& r) {
        gm_structs::TranslateBatchResult x{};
        x.job = r.job;
        x.status = r.status;
        x.error_message = r.error;
        x.process_ms = r.ms;
        for (const Text& t : r.texts) x.results.push_back(describe(r.job, t));
        callback.call(x);
    };
    return front::translate(strings(texts), std::string(from_language), std::string(to_language), std::move(o.names), o.cache, false, std::move(done));
}

std::int32_t translate_cancel(std::int32_t job) { return front::cancel(job); }
std::int32_t translate_cancel_all() { return front::cancel_all(); }
bool translate_is_active(std::int32_t job) { return front::active(job); }
std::int32_t translate_set_names(const std::vector<std::string_view>& names) { return front::set_names(strings(names)); }

// ---- languages ----------------------------------------------------------------------------------------------------------

gm_structs::TranslateDetection translate_detect(std::string_view text, const std::optional<std::vector<std::string_view>>& likely)
{
    std::vector<std::string> prefer;
    if (likely)
        for (const auto& c : *likely) prefer.push_back(clean_code(c));
    gm_structs::TranslateDetection o{};
    for (const Guess& g : detect(clean_utf8(text), prefer))
    {
        gm_structs::TranslateGuess x{};
        x.language = g.code;
        const Language* l = find_language(g.code);
        x.name = l ? l->name : "";
        x.probability = static_cast<double>(g.p);
        o.guesses.push_back(std::move(x));
    }
    if (!o.guesses.empty())
    {
        o.language = o.guesses[0].language;
        o.probability = o.guesses[0].probability;
    }
    return o;
}

gm_structs::TranslateLanguages translate_get_languages()
{
    gm_structs::TranslateLanguages o{};
    for (const Language& l : languages())
    {
        gm_structs::TranslateLanguage x{};
        x.code = l.code;
        x.name = l.name;
        x.own_name = l.own;
        o.languages.push_back(std::move(x));
    }
    return o;
}

std::string translate_get_language_name(std::string_view code)
{
    const Language* l = find_language(clean_code(code));
    return l ? l->name : "";
}

// ---- remembered translations --------------------------------------------------------------------------------------------

std::int32_t translate_cache_set_limit(double bytes) { return front::set_cache(bytes); }
std::int32_t translate_cache_clear()
{
    front::clear_cache();
    return Ok;
}
