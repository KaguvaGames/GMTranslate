// ##### extgen :: Auto-generated file do not edit!! #####

// #####################################################################
// # Macros
// #####################################################################

// #####################################################################
// # Enums
// #####################################################################

enum TranslateStatus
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
}

enum TranslateRoute
{
    None = 0,
    Direct = 1,
    ViaEnglish = 2,
    Same = 3
}

// #####################################################################
// # Constructors
// #####################################################################

/**
 * @returns {Struct.TranslateOptions}
 */
function TranslateOptions() constructor
{
    /**
     * Internally generated hash for quick validation
     * @ignore
     */
    static __uid = 2889010549;

    self.names = undefined;
    self.cache = undefined;

}

/**
 * @returns {Struct.TranslateModelInfo}
 */
function TranslateModelInfo() constructor
{
    /**
     * Internally generated hash for quick validation
     * @ignore
     */
    static __uid = 3579718642;

    self.model = undefined;
    self.ready = undefined;
    self.status = undefined;
    self.error_message = undefined;
    self.from_language = undefined;
    self.to_language = undefined;
    self.name = undefined;
    self.license = undefined;
    self.source = undefined;
    self.memory_bytes = undefined;
    self.load_ms = undefined;

}

/**
 * @returns {Struct.TranslateResult}
 */
function TranslateResult() constructor
{
    /**
     * Internally generated hash for quick validation
     * @ignore
     */
    static __uid = 628812724;

    self.job = undefined;
    self.status = undefined;
    self.error_message = undefined;
    self.text = undefined;
    self.original = undefined;
    self.from_language = undefined;
    self.to_language = undefined;
    self.from_probability = undefined;
    self.route = undefined;
    self.cached = undefined;
    self.process_ms = undefined;

}

/**
 * @returns {Struct.TranslateGuess}
 */
function TranslateGuess() constructor
{
    /**
     * Internally generated hash for quick validation
     * @ignore
     */
    static __uid = 735824610;

    self.language = undefined;
    self.name = undefined;
    self.probability = undefined;

}

/**
 * @returns {Struct.TranslateLanguage}
 */
function TranslateLanguage() constructor
{
    /**
     * Internally generated hash for quick validation
     * @ignore
     */
    static __uid = 2318317611;

    self.code = undefined;
    self.name = undefined;
    self.own_name = undefined;

}

/**
 * @returns {Struct.TranslateStats}
 */
function TranslateStats() constructor
{
    /**
     * Internally generated hash for quick validation
     * @ignore
     */
    static __uid = 1595850908;

    self.models = undefined;
    self.jobs = undefined;
    self.model_bytes = undefined;
    self.cache_texts = undefined;
    self.cache_bytes = undefined;

}

/**
 * @returns {Struct.TranslateModels}
 */
function TranslateModels() constructor
{
    /**
     * Internally generated hash for quick validation
     * @ignore
     */
    static __uid = 2600043963;

    self.models = undefined;

}

/**
 * @returns {Struct.TranslateBatchResult}
 */
function TranslateBatchResult() constructor
{
    /**
     * Internally generated hash for quick validation
     * @ignore
     */
    static __uid = 799306050;

    self.job = undefined;
    self.status = undefined;
    self.error_message = undefined;
    self.results = undefined;
    self.process_ms = undefined;

}

/**
 * @returns {Struct.TranslateDetection}
 */
function TranslateDetection() constructor
{
    /**
     * Internally generated hash for quick validation
     * @ignore
     */
    static __uid = 3640523292;

    self.language = undefined;
    self.probability = undefined;
    self.guesses = undefined;

}

/**
 * @returns {Struct.TranslateLanguages}
 */
function TranslateLanguages() constructor
{
    /**
     * Internally generated hash for quick validation
     * @ignore
     */
    static __uid = 3750507144;

    self.languages = undefined;

}

// #####################################################################
// # Codecs
// #####################################################################

/**
 * @func __TranslateOptions_encode(_inst, _buffer, _offset, _where)
 * @param {Struct.TranslateOptions} _inst
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @param {String} _where
 * @ignore
 */
function __TranslateOptions_encode(_inst, _buffer, _offset, _where = _GMFUNCTION_)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);
    with (_inst)
    {
        // field: names, type: optional<String[]>
        if (is_undefined(self.names))
        {
            buffer_write(_buffer, buffer_bool, false);
        }
        else
        {
            buffer_write(_buffer, buffer_bool, true);
            if (!is_array(self.names)) show_error($"{_where} :: self.names expected array", true);
            var __length__ = array_length(self.names);
            buffer_write(_buffer, buffer_u32, __length__);
            for (var _i = 0; _i < __length__; ++_i)
            {
                if (!is_string(self.names[_i])) show_error($"{_where} :: self.names[_i] expected string", true);
                __translate_put_text(_buffer, self.names[_i]);
            }
        }

        // field: cache, type: optional<Bool>
        if (is_undefined(self.cache))
        {
            buffer_write(_buffer, buffer_bool, false);
        }
        else
        {
            buffer_write(_buffer, buffer_bool, true);
            if (!is_bool(self.cache)) show_error($"{_where} :: self.cache expected bool", true);
            buffer_write(_buffer, buffer_bool, self.cache);
        }

    }
}

/**
 * @func __TranslateOptions_decode(_buffer, _offset)
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @returns {Struct.TranslateOptions}
 * @ignore
 */
function __TranslateOptions_decode(_buffer, _offset)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);

    var _inst = new TranslateOptions();
    with (_inst)
    {
        // field: names, type: optional<String[]>
        if (buffer_read(_buffer, buffer_bool))
        {
            var __length__ = buffer_read(_buffer, buffer_u32);
            self.names = array_create(__length__);
            for (var _i = 0; _i < __length__; ++_i)
            {
                buffer_read(_buffer, buffer_u32);
                self.names[_i] = buffer_read(_buffer, buffer_string);
            }
        }
        else
        {
            self.names = undefined;
        }

        // field: cache, type: optional<Bool>
        if (buffer_read(_buffer, buffer_bool))
        {
            self.cache = bool(buffer_read(_buffer, buffer_bool));
        }
        else
        {
            self.cache = undefined;
        }

    }

    return _inst;
}

/**
 * @func __TranslateModelInfo_encode(_inst, _buffer, _offset, _where)
 * @param {Struct.TranslateModelInfo} _inst
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @param {String} _where
 * @ignore
 */
function __TranslateModelInfo_encode(_inst, _buffer, _offset, _where = _GMFUNCTION_)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);
    with (_inst)
    {
        // field: model, type: Int32
        if (!is_numeric(self.model)) show_error($"{_where} :: self.model expected number", true);
        buffer_write(_buffer, buffer_s32, self.model);

        // field: ready, type: Bool
        if (!is_bool(self.ready)) show_error($"{_where} :: self.ready expected bool", true);
        buffer_write(_buffer, buffer_bool, self.ready);

        // field: status, type: Int32
        if (!is_numeric(self.status)) show_error($"{_where} :: self.status expected number", true);
        buffer_write(_buffer, buffer_s32, self.status);

        // field: error_message, type: String
        if (!is_string(self.error_message)) show_error($"{_where} :: self.error_message expected string", true);
        __translate_put_text(_buffer, self.error_message);

        // field: from_language, type: String
        if (!is_string(self.from_language)) show_error($"{_where} :: self.from_language expected string", true);
        __translate_put_text(_buffer, self.from_language);

        // field: to_language, type: String
        if (!is_string(self.to_language)) show_error($"{_where} :: self.to_language expected string", true);
        __translate_put_text(_buffer, self.to_language);

        // field: name, type: String
        if (!is_string(self.name)) show_error($"{_where} :: self.name expected string", true);
        __translate_put_text(_buffer, self.name);

        // field: license, type: String
        if (!is_string(self.license)) show_error($"{_where} :: self.license expected string", true);
        __translate_put_text(_buffer, self.license);

        // field: source, type: String
        if (!is_string(self.source)) show_error($"{_where} :: self.source expected string", true);
        __translate_put_text(_buffer, self.source);

        // field: memory_bytes, type: Float64
        if (!is_numeric(self.memory_bytes)) show_error($"{_where} :: self.memory_bytes expected number", true);
        buffer_write(_buffer, buffer_f64, self.memory_bytes);

        // field: load_ms, type: Float64
        if (!is_numeric(self.load_ms)) show_error($"{_where} :: self.load_ms expected number", true);
        buffer_write(_buffer, buffer_f64, self.load_ms);

    }
}

/**
 * @func __TranslateModelInfo_decode(_buffer, _offset)
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @returns {Struct.TranslateModelInfo}
 * @ignore
 */
function __TranslateModelInfo_decode(_buffer, _offset)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);

    var _inst = new TranslateModelInfo();
    with (_inst)
    {
        // field: model, type: Int32
        self.model = buffer_read(_buffer, buffer_s32);

        // field: ready, type: Bool
        self.ready = bool(buffer_read(_buffer, buffer_bool));

        // field: status, type: Int32
        self.status = buffer_read(_buffer, buffer_s32);

        // field: error_message, type: String
        buffer_read(_buffer, buffer_u32);
        self.error_message = buffer_read(_buffer, buffer_string);

        // field: from_language, type: String
        buffer_read(_buffer, buffer_u32);
        self.from_language = buffer_read(_buffer, buffer_string);

        // field: to_language, type: String
        buffer_read(_buffer, buffer_u32);
        self.to_language = buffer_read(_buffer, buffer_string);

        // field: name, type: String
        buffer_read(_buffer, buffer_u32);
        self.name = buffer_read(_buffer, buffer_string);

        // field: license, type: String
        buffer_read(_buffer, buffer_u32);
        self.license = buffer_read(_buffer, buffer_string);

        // field: source, type: String
        buffer_read(_buffer, buffer_u32);
        self.source = buffer_read(_buffer, buffer_string);

        // field: memory_bytes, type: Float64
        self.memory_bytes = buffer_read(_buffer, buffer_f64);

        // field: load_ms, type: Float64
        self.load_ms = buffer_read(_buffer, buffer_f64);

    }

    return _inst;
}

/**
 * @func __TranslateResult_encode(_inst, _buffer, _offset, _where)
 * @param {Struct.TranslateResult} _inst
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @param {String} _where
 * @ignore
 */
function __TranslateResult_encode(_inst, _buffer, _offset, _where = _GMFUNCTION_)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);
    with (_inst)
    {
        // field: job, type: Int32
        if (!is_numeric(self.job)) show_error($"{_where} :: self.job expected number", true);
        buffer_write(_buffer, buffer_s32, self.job);

        // field: status, type: Int32
        if (!is_numeric(self.status)) show_error($"{_where} :: self.status expected number", true);
        buffer_write(_buffer, buffer_s32, self.status);

        // field: error_message, type: String
        if (!is_string(self.error_message)) show_error($"{_where} :: self.error_message expected string", true);
        __translate_put_text(_buffer, self.error_message);

        // field: text, type: String
        if (!is_string(self.text)) show_error($"{_where} :: self.text expected string", true);
        __translate_put_text(_buffer, self.text);

        // field: original, type: String
        if (!is_string(self.original)) show_error($"{_where} :: self.original expected string", true);
        __translate_put_text(_buffer, self.original);

        // field: from_language, type: String
        if (!is_string(self.from_language)) show_error($"{_where} :: self.from_language expected string", true);
        __translate_put_text(_buffer, self.from_language);

        // field: to_language, type: String
        if (!is_string(self.to_language)) show_error($"{_where} :: self.to_language expected string", true);
        __translate_put_text(_buffer, self.to_language);

        // field: from_probability, type: Float64
        if (!is_numeric(self.from_probability)) show_error($"{_where} :: self.from_probability expected number", true);
        buffer_write(_buffer, buffer_f64, self.from_probability);

        // field: route, type: Int32
        if (!is_numeric(self.route)) show_error($"{_where} :: self.route expected number", true);
        buffer_write(_buffer, buffer_s32, self.route);

        // field: cached, type: Bool
        if (!is_bool(self.cached)) show_error($"{_where} :: self.cached expected bool", true);
        buffer_write(_buffer, buffer_bool, self.cached);

        // field: process_ms, type: Float64
        if (!is_numeric(self.process_ms)) show_error($"{_where} :: self.process_ms expected number", true);
        buffer_write(_buffer, buffer_f64, self.process_ms);

    }
}

/**
 * @func __TranslateResult_decode(_buffer, _offset)
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @returns {Struct.TranslateResult}
 * @ignore
 */
function __TranslateResult_decode(_buffer, _offset)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);

    var _inst = new TranslateResult();
    with (_inst)
    {
        // field: job, type: Int32
        self.job = buffer_read(_buffer, buffer_s32);

        // field: status, type: Int32
        self.status = buffer_read(_buffer, buffer_s32);

        // field: error_message, type: String
        buffer_read(_buffer, buffer_u32);
        self.error_message = buffer_read(_buffer, buffer_string);

        // field: text, type: String
        buffer_read(_buffer, buffer_u32);
        self.text = buffer_read(_buffer, buffer_string);

        // field: original, type: String
        buffer_read(_buffer, buffer_u32);
        self.original = buffer_read(_buffer, buffer_string);

        // field: from_language, type: String
        buffer_read(_buffer, buffer_u32);
        self.from_language = buffer_read(_buffer, buffer_string);

        // field: to_language, type: String
        buffer_read(_buffer, buffer_u32);
        self.to_language = buffer_read(_buffer, buffer_string);

        // field: from_probability, type: Float64
        self.from_probability = buffer_read(_buffer, buffer_f64);

        // field: route, type: Int32
        self.route = buffer_read(_buffer, buffer_s32);

        // field: cached, type: Bool
        self.cached = bool(buffer_read(_buffer, buffer_bool));

        // field: process_ms, type: Float64
        self.process_ms = buffer_read(_buffer, buffer_f64);

    }

    return _inst;
}

/**
 * @func __TranslateGuess_encode(_inst, _buffer, _offset, _where)
 * @param {Struct.TranslateGuess} _inst
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @param {String} _where
 * @ignore
 */
function __TranslateGuess_encode(_inst, _buffer, _offset, _where = _GMFUNCTION_)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);
    with (_inst)
    {
        // field: language, type: String
        if (!is_string(self.language)) show_error($"{_where} :: self.language expected string", true);
        __translate_put_text(_buffer, self.language);

        // field: name, type: String
        if (!is_string(self.name)) show_error($"{_where} :: self.name expected string", true);
        __translate_put_text(_buffer, self.name);

        // field: probability, type: Float64
        if (!is_numeric(self.probability)) show_error($"{_where} :: self.probability expected number", true);
        buffer_write(_buffer, buffer_f64, self.probability);

    }
}

/**
 * @func __TranslateGuess_decode(_buffer, _offset)
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @returns {Struct.TranslateGuess}
 * @ignore
 */
function __TranslateGuess_decode(_buffer, _offset)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);

    var _inst = new TranslateGuess();
    with (_inst)
    {
        // field: language, type: String
        buffer_read(_buffer, buffer_u32);
        self.language = buffer_read(_buffer, buffer_string);

        // field: name, type: String
        buffer_read(_buffer, buffer_u32);
        self.name = buffer_read(_buffer, buffer_string);

        // field: probability, type: Float64
        self.probability = buffer_read(_buffer, buffer_f64);

    }

    return _inst;
}

/**
 * @func __TranslateLanguage_encode(_inst, _buffer, _offset, _where)
 * @param {Struct.TranslateLanguage} _inst
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @param {String} _where
 * @ignore
 */
function __TranslateLanguage_encode(_inst, _buffer, _offset, _where = _GMFUNCTION_)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);
    with (_inst)
    {
        // field: code, type: String
        if (!is_string(self.code)) show_error($"{_where} :: self.code expected string", true);
        __translate_put_text(_buffer, self.code);

        // field: name, type: String
        if (!is_string(self.name)) show_error($"{_where} :: self.name expected string", true);
        __translate_put_text(_buffer, self.name);

        // field: own_name, type: String
        if (!is_string(self.own_name)) show_error($"{_where} :: self.own_name expected string", true);
        __translate_put_text(_buffer, self.own_name);

    }
}

/**
 * @func __TranslateLanguage_decode(_buffer, _offset)
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @returns {Struct.TranslateLanguage}
 * @ignore
 */
function __TranslateLanguage_decode(_buffer, _offset)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);

    var _inst = new TranslateLanguage();
    with (_inst)
    {
        // field: code, type: String
        buffer_read(_buffer, buffer_u32);
        self.code = buffer_read(_buffer, buffer_string);

        // field: name, type: String
        buffer_read(_buffer, buffer_u32);
        self.name = buffer_read(_buffer, buffer_string);

        // field: own_name, type: String
        buffer_read(_buffer, buffer_u32);
        self.own_name = buffer_read(_buffer, buffer_string);

    }

    return _inst;
}

/**
 * @func __TranslateStats_encode(_inst, _buffer, _offset, _where)
 * @param {Struct.TranslateStats} _inst
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @param {String} _where
 * @ignore
 */
function __TranslateStats_encode(_inst, _buffer, _offset, _where = _GMFUNCTION_)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);
    with (_inst)
    {
        // field: models, type: Int32
        if (!is_numeric(self.models)) show_error($"{_where} :: self.models expected number", true);
        buffer_write(_buffer, buffer_s32, self.models);

        // field: jobs, type: Int32
        if (!is_numeric(self.jobs)) show_error($"{_where} :: self.jobs expected number", true);
        buffer_write(_buffer, buffer_s32, self.jobs);

        // field: model_bytes, type: Float64
        if (!is_numeric(self.model_bytes)) show_error($"{_where} :: self.model_bytes expected number", true);
        buffer_write(_buffer, buffer_f64, self.model_bytes);

        // field: cache_texts, type: Int32
        if (!is_numeric(self.cache_texts)) show_error($"{_where} :: self.cache_texts expected number", true);
        buffer_write(_buffer, buffer_s32, self.cache_texts);

        // field: cache_bytes, type: Float64
        if (!is_numeric(self.cache_bytes)) show_error($"{_where} :: self.cache_bytes expected number", true);
        buffer_write(_buffer, buffer_f64, self.cache_bytes);

    }
}

/**
 * @func __TranslateStats_decode(_buffer, _offset)
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @returns {Struct.TranslateStats}
 * @ignore
 */
function __TranslateStats_decode(_buffer, _offset)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);

    var _inst = new TranslateStats();
    with (_inst)
    {
        // field: models, type: Int32
        self.models = buffer_read(_buffer, buffer_s32);

        // field: jobs, type: Int32
        self.jobs = buffer_read(_buffer, buffer_s32);

        // field: model_bytes, type: Float64
        self.model_bytes = buffer_read(_buffer, buffer_f64);

        // field: cache_texts, type: Int32
        self.cache_texts = buffer_read(_buffer, buffer_s32);

        // field: cache_bytes, type: Float64
        self.cache_bytes = buffer_read(_buffer, buffer_f64);

    }

    return _inst;
}

/**
 * @func __TranslateModels_encode(_inst, _buffer, _offset, _where)
 * @param {Struct.TranslateModels} _inst
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @param {String} _where
 * @ignore
 */
function __TranslateModels_encode(_inst, _buffer, _offset, _where = _GMFUNCTION_)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);
    with (_inst)
    {
        // field: models, type: struct TranslateModelInfo[]
        if (!is_array(self.models)) show_error($"{_where} :: self.models expected array", true);
        var __length__ = array_length(self.models);
        buffer_write(_buffer, buffer_u32, __length__);
        for (var _i = 0; _i < __length__; ++_i)
        {
            if (self.models[_i].__uid != 3579718642) show_error($"{_where} :: self.models[_i] expected TranslateModelInfo", true);
            __TranslateModelInfo_encode(self.models[_i], _buffer, buffer_tell(_buffer), _where);
        }

    }
}

/**
 * @func __TranslateModels_decode(_buffer, _offset)
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @returns {Struct.TranslateModels}
 * @ignore
 */
function __TranslateModels_decode(_buffer, _offset)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);

    var _inst = new TranslateModels();
    with (_inst)
    {
        // field: models, type: struct TranslateModelInfo[]
        var __length__ = buffer_read(_buffer, buffer_u32);
        self.models = array_create(__length__);
        for (var _i = 0; _i < __length__; ++_i)
        {
            self.models[_i] = __TranslateModelInfo_decode(_buffer, buffer_tell(_buffer));
        }

    }

    return _inst;
}

/**
 * @func __TranslateBatchResult_encode(_inst, _buffer, _offset, _where)
 * @param {Struct.TranslateBatchResult} _inst
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @param {String} _where
 * @ignore
 */
function __TranslateBatchResult_encode(_inst, _buffer, _offset, _where = _GMFUNCTION_)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);
    with (_inst)
    {
        // field: job, type: Int32
        if (!is_numeric(self.job)) show_error($"{_where} :: self.job expected number", true);
        buffer_write(_buffer, buffer_s32, self.job);

        // field: status, type: Int32
        if (!is_numeric(self.status)) show_error($"{_where} :: self.status expected number", true);
        buffer_write(_buffer, buffer_s32, self.status);

        // field: error_message, type: String
        if (!is_string(self.error_message)) show_error($"{_where} :: self.error_message expected string", true);
        __translate_put_text(_buffer, self.error_message);

        // field: results, type: struct TranslateResult[]
        if (!is_array(self.results)) show_error($"{_where} :: self.results expected array", true);
        var __length__ = array_length(self.results);
        buffer_write(_buffer, buffer_u32, __length__);
        for (var _i = 0; _i < __length__; ++_i)
        {
            if (self.results[_i].__uid != 628812724) show_error($"{_where} :: self.results[_i] expected TranslateResult", true);
            __TranslateResult_encode(self.results[_i], _buffer, buffer_tell(_buffer), _where);
        }

        // field: process_ms, type: Float64
        if (!is_numeric(self.process_ms)) show_error($"{_where} :: self.process_ms expected number", true);
        buffer_write(_buffer, buffer_f64, self.process_ms);

    }
}

/**
 * @func __TranslateBatchResult_decode(_buffer, _offset)
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @returns {Struct.TranslateBatchResult}
 * @ignore
 */
function __TranslateBatchResult_decode(_buffer, _offset)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);

    var _inst = new TranslateBatchResult();
    with (_inst)
    {
        // field: job, type: Int32
        self.job = buffer_read(_buffer, buffer_s32);

        // field: status, type: Int32
        self.status = buffer_read(_buffer, buffer_s32);

        // field: error_message, type: String
        buffer_read(_buffer, buffer_u32);
        self.error_message = buffer_read(_buffer, buffer_string);

        // field: results, type: struct TranslateResult[]
        var __length__ = buffer_read(_buffer, buffer_u32);
        self.results = array_create(__length__);
        for (var _i = 0; _i < __length__; ++_i)
        {
            self.results[_i] = __TranslateResult_decode(_buffer, buffer_tell(_buffer));
        }

        // field: process_ms, type: Float64
        self.process_ms = buffer_read(_buffer, buffer_f64);

    }

    return _inst;
}

/**
 * @func __TranslateDetection_encode(_inst, _buffer, _offset, _where)
 * @param {Struct.TranslateDetection} _inst
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @param {String} _where
 * @ignore
 */
function __TranslateDetection_encode(_inst, _buffer, _offset, _where = _GMFUNCTION_)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);
    with (_inst)
    {
        // field: language, type: String
        if (!is_string(self.language)) show_error($"{_where} :: self.language expected string", true);
        __translate_put_text(_buffer, self.language);

        // field: probability, type: Float64
        if (!is_numeric(self.probability)) show_error($"{_where} :: self.probability expected number", true);
        buffer_write(_buffer, buffer_f64, self.probability);

        // field: guesses, type: struct TranslateGuess[]
        if (!is_array(self.guesses)) show_error($"{_where} :: self.guesses expected array", true);
        var __length__ = array_length(self.guesses);
        buffer_write(_buffer, buffer_u32, __length__);
        for (var _i = 0; _i < __length__; ++_i)
        {
            if (self.guesses[_i].__uid != 735824610) show_error($"{_where} :: self.guesses[_i] expected TranslateGuess", true);
            __TranslateGuess_encode(self.guesses[_i], _buffer, buffer_tell(_buffer), _where);
        }

    }
}

/**
 * @func __TranslateDetection_decode(_buffer, _offset)
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @returns {Struct.TranslateDetection}
 * @ignore
 */
function __TranslateDetection_decode(_buffer, _offset)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);

    var _inst = new TranslateDetection();
    with (_inst)
    {
        // field: language, type: String
        buffer_read(_buffer, buffer_u32);
        self.language = buffer_read(_buffer, buffer_string);

        // field: probability, type: Float64
        self.probability = buffer_read(_buffer, buffer_f64);

        // field: guesses, type: struct TranslateGuess[]
        var __length__ = buffer_read(_buffer, buffer_u32);
        self.guesses = array_create(__length__);
        for (var _i = 0; _i < __length__; ++_i)
        {
            self.guesses[_i] = __TranslateGuess_decode(_buffer, buffer_tell(_buffer));
        }

    }

    return _inst;
}

/**
 * @func __TranslateLanguages_encode(_inst, _buffer, _offset, _where)
 * @param {Struct.TranslateLanguages} _inst
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @param {String} _where
 * @ignore
 */
function __TranslateLanguages_encode(_inst, _buffer, _offset, _where = _GMFUNCTION_)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);
    with (_inst)
    {
        // field: languages, type: struct TranslateLanguage[]
        if (!is_array(self.languages)) show_error($"{_where} :: self.languages expected array", true);
        var __length__ = array_length(self.languages);
        buffer_write(_buffer, buffer_u32, __length__);
        for (var _i = 0; _i < __length__; ++_i)
        {
            if (self.languages[_i].__uid != 2318317611) show_error($"{_where} :: self.languages[_i] expected TranslateLanguage", true);
            __TranslateLanguage_encode(self.languages[_i], _buffer, buffer_tell(_buffer), _where);
        }

    }
}

/**
 * @func __TranslateLanguages_decode(_buffer, _offset)
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @returns {Struct.TranslateLanguages}
 * @ignore
 */
function __TranslateLanguages_decode(_buffer, _offset)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);

    var _inst = new TranslateLanguages();
    with (_inst)
    {
        // field: languages, type: struct TranslateLanguage[]
        var __length__ = buffer_read(_buffer, buffer_u32);
        self.languages = array_create(__length__);
        for (var _i = 0; _i < __length__; ++_i)
        {
            self.languages[_i] = __TranslateLanguage_decode(_buffer, buffer_tell(_buffer));
        }

    }

    return _inst;
}

// #####################################################################
// # Functions
// #####################################################################

// Skipping function translate_get_version (no wrapper is required)


// Skipping function translate_get_support (no wrapper is required)


// Skipping function translate_get_support_reason (no wrapper is required)


// Skipping function translate_last_error (no wrapper is required)


/**
 * @returns {Struct.TranslateStats}
 */
function translate_get_stats()
{
    var __available__ = __GMTranslate_is_available();
    if (!__available__) return;

    var __ret_buffer__ = __ext_core_get_ret_buffer();

    var __return_value__ = __translate_get_stats(buffer_get_address(__ret_buffer__), buffer_get_size(__ret_buffer__));
    if (os_browser != browser_not_a_browser) buffer_set_used_size(__ret_buffer__, buffer_get_size(__ret_buffer__));   // patch_callbacks_web.py

    var __result__ = undefined;
    __result__ = __TranslateStats_decode(__ret_buffer__, buffer_tell(__ret_buffer__));
    return __result__;
}

// Skipping function translate_shutdown (no wrapper is required)


/**
 * @param {String} _path
 * @param {Function} _callback
 * @returns {Real}
 */
function translate_model_load(_path, _callback)
{
    var __available__ = __GMTranslate_is_available();
    if (!__available__) return;

    var __dispatcher__ = __GMTranslate_get_dispatcher();

    var __args_buffer__ = __ext_core_get_args_buffer();

    // param: _path, type: String
    if (!is_string(_path)) show_error($"{_GMFUNCTION_} :: _path expected string", true);
    __translate_put_text(__args_buffer__, _path);

    // param: _callback, type: optional<Function>
    if (is_undefined(_callback))
    {
        buffer_write(__args_buffer__, buffer_bool, false);
    }
    else
    {
        buffer_write(__args_buffer__, buffer_bool, true);
        if (!is_callable(_callback)) show_error($"{_GMFUNCTION_} :: _callback expected callable type", true);
        var _callback_handle = __ext_core_function_register(_callback, __dispatcher__);
        buffer_write(__args_buffer__, buffer_u64, _callback_handle);
    }

    var __return_value__ = __translate_model_load(buffer_get_address(__args_buffer__), buffer_tell(__args_buffer__));

    return __return_value__;
}

/**
 * @param {Id.Buffer} _model_data
 * @param {Real} _offset
 * @param {Real} _size
 * @param {Function} _callback
 * @returns {Real}
 */
function translate_model_load_buffer(_model_data, _offset, _size, _callback)
{
    var __available__ = __GMTranslate_is_available();
    if (!__available__) return;

    var __dispatcher__ = __GMTranslate_get_dispatcher();

    var __args_buffer__ = __ext_core_get_args_buffer();

    // param: _model_data, type: Buffer
    if (!buffer_exists(_model_data)) show_error($"{_GMFUNCTION_} :: _model_data expected Id.Buffer", true);

    // param: _offset, type: Int32
    if (!is_numeric(_offset)) show_error($"{_GMFUNCTION_} :: _offset expected number", true);
    buffer_write(__args_buffer__, buffer_s32, _offset);

    // param: _size, type: Int32
    if (!is_numeric(_size)) show_error($"{_GMFUNCTION_} :: _size expected number", true);
    buffer_write(__args_buffer__, buffer_s32, _size);

    // param: _callback, type: optional<Function>
    if (is_undefined(_callback))
    {
        buffer_write(__args_buffer__, buffer_bool, false);
    }
    else
    {
        buffer_write(__args_buffer__, buffer_bool, true);
        if (!is_callable(_callback)) show_error($"{_GMFUNCTION_} :: _callback expected callable type", true);
        var _callback_handle = __ext_core_function_register(_callback, __dispatcher__);
        buffer_write(__args_buffer__, buffer_u64, _callback_handle);
    }

    __GMTranslate_queue_buffer(buffer_get_address(_model_data), buffer_get_size(_model_data));
    var __return_value__ = __translate_model_load_buffer(buffer_get_address(__args_buffer__), buffer_tell(__args_buffer__));

    return __return_value__;
}

// Skipping function translate_model_free (no wrapper is required)


/**
 * @param {Real} _model
 * @returns {Struct.TranslateModelInfo}
 */
function translate_model_get_info(_model)
{
    var __available__ = __GMTranslate_is_available();
    if (!__available__) return;

    var __ret_buffer__ = __ext_core_get_ret_buffer();

    var __return_value__ = __translate_model_get_info(_model, buffer_get_address(__ret_buffer__), buffer_get_size(__ret_buffer__));
    if (os_browser != browser_not_a_browser) buffer_set_used_size(__ret_buffer__, buffer_get_size(__ret_buffer__));   // patch_callbacks_web.py

    var __result__ = undefined;
    __result__ = __TranslateModelInfo_decode(__ret_buffer__, buffer_tell(__ret_buffer__));
    return __result__;
}

// Skipping function translate_model_is_ready (no wrapper is required)


/**
 * @returns {Struct.TranslateModels}
 */
function translate_get_models()
{
    var __available__ = __GMTranslate_is_available();
    if (!__available__) return;

    var __ret_buffer__ = __ext_core_get_ret_buffer();

    var __return_value__ = __translate_get_models(buffer_get_address(__ret_buffer__), buffer_get_size(__ret_buffer__));
    if (os_browser != browser_not_a_browser) buffer_set_used_size(__ret_buffer__, buffer_get_size(__ret_buffer__));   // patch_callbacks_web.py

    var __result__ = undefined;
    __result__ = __TranslateModels_decode(__ret_buffer__, buffer_tell(__ret_buffer__));
    return __result__;
}

// Skipping function translate_can (no wrapper is required)


/**
 * @param {String} _text
 * @param {String} _from_language
 * @param {String} _to_language
 * @param {Struct.TranslateOptions} _options
 * @param {Function} _callback
 * @returns {Real}
 */
function translate_text(_text, _from_language, _to_language, _options, _callback)
{
    var __available__ = __GMTranslate_is_available();
    if (!__available__) return;

    var __dispatcher__ = __GMTranslate_get_dispatcher();

    var __args_buffer__ = __ext_core_get_args_buffer();

    // param: _text, type: String
    if (!is_string(_text)) show_error($"{_GMFUNCTION_} :: _text expected string", true);
    __translate_put_text(__args_buffer__, _text);

    // param: _from_language, type: String
    if (!is_string(_from_language)) show_error($"{_GMFUNCTION_} :: _from_language expected string", true);
    __translate_put_text(__args_buffer__, _from_language);

    // param: _to_language, type: String
    if (!is_string(_to_language)) show_error($"{_GMFUNCTION_} :: _to_language expected string", true);
    __translate_put_text(__args_buffer__, _to_language);

    // param: _options, type: optional<struct TranslateOptions>
    if (is_undefined(_options))
    {
        buffer_write(__args_buffer__, buffer_bool, false);
    }
    else
    {
        buffer_write(__args_buffer__, buffer_bool, true);
        if (_options.__uid != 2889010549) show_error($"{_GMFUNCTION_} :: _options expected TranslateOptions", true);
        __TranslateOptions_encode(_options, __args_buffer__, buffer_tell(__args_buffer__), _GMFUNCTION_);
    }

    // param: _callback, type: optional<Function>
    if (is_undefined(_callback))
    {
        buffer_write(__args_buffer__, buffer_bool, false);
    }
    else
    {
        buffer_write(__args_buffer__, buffer_bool, true);
        if (!is_callable(_callback)) show_error($"{_GMFUNCTION_} :: _callback expected callable type", true);
        var _callback_handle = __ext_core_function_register(_callback, __dispatcher__);
        buffer_write(__args_buffer__, buffer_u64, _callback_handle);
    }

    var __return_value__ = __translate_text(buffer_get_address(__args_buffer__), buffer_tell(__args_buffer__));

    return __return_value__;
}

/**
 * @param {Array[String]} _texts
 * @param {String} _from_language
 * @param {String} _to_language
 * @param {Struct.TranslateOptions} _options
 * @param {Function} _callback
 * @returns {Real}
 */
function translate_batch(_texts, _from_language, _to_language, _options, _callback)
{
    var __available__ = __GMTranslate_is_available();
    if (!__available__) return;

    var __dispatcher__ = __GMTranslate_get_dispatcher();

    var __args_buffer__ = __ext_core_get_args_buffer();

    // param: _texts, type: String[]
    if (!is_array(_texts)) show_error($"{_GMFUNCTION_} :: _texts expected array", true);
    var __length__ = array_length(_texts);
    buffer_write(__args_buffer__, buffer_u32, __length__);
    for (var _i = 0; _i < __length__; ++_i)
    {
        if (!is_string(_texts[_i])) show_error($"{_GMFUNCTION_} :: _texts[_i] expected string", true);
        __translate_put_text(__args_buffer__, _texts[_i]);
    }

    // param: _from_language, type: String
    if (!is_string(_from_language)) show_error($"{_GMFUNCTION_} :: _from_language expected string", true);
    __translate_put_text(__args_buffer__, _from_language);

    // param: _to_language, type: String
    if (!is_string(_to_language)) show_error($"{_GMFUNCTION_} :: _to_language expected string", true);
    __translate_put_text(__args_buffer__, _to_language);

    // param: _options, type: optional<struct TranslateOptions>
    if (is_undefined(_options))
    {
        buffer_write(__args_buffer__, buffer_bool, false);
    }
    else
    {
        buffer_write(__args_buffer__, buffer_bool, true);
        if (_options.__uid != 2889010549) show_error($"{_GMFUNCTION_} :: _options expected TranslateOptions", true);
        __TranslateOptions_encode(_options, __args_buffer__, buffer_tell(__args_buffer__), _GMFUNCTION_);
    }

    // param: _callback, type: optional<Function>
    if (is_undefined(_callback))
    {
        buffer_write(__args_buffer__, buffer_bool, false);
    }
    else
    {
        buffer_write(__args_buffer__, buffer_bool, true);
        if (!is_callable(_callback)) show_error($"{_GMFUNCTION_} :: _callback expected callable type", true);
        var _callback_handle = __ext_core_function_register(_callback, __dispatcher__);
        buffer_write(__args_buffer__, buffer_u64, _callback_handle);
    }

    var __return_value__ = __translate_batch(buffer_get_address(__args_buffer__), buffer_tell(__args_buffer__));

    return __return_value__;
}

// Skipping function translate_cancel (no wrapper is required)


// Skipping function translate_cancel_all (no wrapper is required)


// Skipping function translate_is_active (no wrapper is required)


/**
 * @param {Array[String]} _names
 * @returns {Real}
 */
function translate_set_names(_names)
{
    var __available__ = __GMTranslate_is_available();
    if (!__available__) return;

    var __args_buffer__ = __ext_core_get_args_buffer();

    // param: _names, type: String[]
    if (!is_array(_names)) show_error($"{_GMFUNCTION_} :: _names expected array", true);
    var __length__ = array_length(_names);
    buffer_write(__args_buffer__, buffer_u32, __length__);
    for (var _i = 0; _i < __length__; ++_i)
    {
        if (!is_string(_names[_i])) show_error($"{_GMFUNCTION_} :: _names[_i] expected string", true);
        __translate_put_text(__args_buffer__, _names[_i]);
    }

    var __return_value__ = __translate_set_names(buffer_get_address(__args_buffer__), buffer_tell(__args_buffer__));

    return __return_value__;
}

/**
 * @param {String} _text
 * @param {Array[String]} _likely
 * @returns {Struct.TranslateDetection}
 */
function translate_detect(_text, _likely)
{
    var __available__ = __GMTranslate_is_available();
    if (!__available__) return;

    var __args_buffer__ = __ext_core_get_args_buffer();

    // param: _text, type: String
    if (!is_string(_text)) show_error($"{_GMFUNCTION_} :: _text expected string", true);
    __translate_put_text(__args_buffer__, _text);

    // param: _likely, type: optional<String[]>
    if (is_undefined(_likely))
    {
        buffer_write(__args_buffer__, buffer_bool, false);
    }
    else
    {
        buffer_write(__args_buffer__, buffer_bool, true);
        if (!is_array(_likely)) show_error($"{_GMFUNCTION_} :: _likely expected array", true);
        var __length__ = array_length(_likely);
        buffer_write(__args_buffer__, buffer_u32, __length__);
        for (var _i = 0; _i < __length__; ++_i)
        {
            if (!is_string(_likely[_i])) show_error($"{_GMFUNCTION_} :: _likely[_i] expected string", true);
            __translate_put_text(__args_buffer__, _likely[_i]);
        }
    }

    var __ret_buffer__ = __ext_core_get_ret_buffer();

    var __return_value__ = __translate_detect(buffer_get_address(__args_buffer__), buffer_tell(__args_buffer__), buffer_get_address(__ret_buffer__), buffer_get_size(__ret_buffer__));
    if (os_browser != browser_not_a_browser) buffer_set_used_size(__ret_buffer__, buffer_get_size(__ret_buffer__));   // patch_callbacks_web.py

    var __result__ = undefined;
    __result__ = __TranslateDetection_decode(__ret_buffer__, buffer_tell(__ret_buffer__));
    return __result__;
}

/**
 * @returns {Struct.TranslateLanguages}
 */
function translate_get_languages()
{
    var __available__ = __GMTranslate_is_available();
    if (!__available__) return;

    var __ret_buffer__ = __ext_core_get_ret_buffer();

    var __return_value__ = __translate_get_languages(buffer_get_address(__ret_buffer__), buffer_get_size(__ret_buffer__));
    if (os_browser != browser_not_a_browser) buffer_set_used_size(__ret_buffer__, buffer_get_size(__ret_buffer__));   // patch_callbacks_web.py

    var __result__ = undefined;
    __result__ = __TranslateLanguages_decode(__ret_buffer__, buffer_tell(__ret_buffer__));
    return __result__;
}

// Skipping function translate_get_language_name (no wrapper is required)


// Skipping function translate_cache_set_limit (no wrapper is required)


// Skipping function translate_cache_clear (no wrapper is required)


/// @ignore
function __GMTranslate_get_decoders()
{
    static __decoders__ = [
        __TranslateOptions_decode,
        __TranslateModelInfo_decode,
        __TranslateResult_decode,
        __TranslateGuess_decode,
        __TranslateLanguage_decode,
        __TranslateStats_decode,
        __TranslateModels_decode,
        __TranslateBatchResult_decode,
        __TranslateDetection_decode,
        __TranslateLanguages_decode
    ];
    return __decoders__;
}
/// @ignore
function __GMTranslate_get_dispatcher()
{
    static __dispatcher__ = new __GMNativeFunctionDispatcher(function(_buffer, _size) {
        // tools/patch_callbacks_web.py
        var _n = __GMTranslate_invocation_handler(_buffer, _size);
        if (_n > 0 && os_browser != browser_not_a_browser)
        {
            var _b = __ext_core_get_async_buffer(); // writes "undefined" over the first byte
            buffer_set_used_size(_b, _n);
            buffer_poke(_b, 0, buffer_u8, EXT_CORE_GM_TYPE_ARRAY);
        }
        return _n;
    }, __GMTranslate_get_decoders());
    return __dispatcher__;
}
/// @ignore
function __GMTranslate_is_available()
{
    static __available__ = extension_exists("GMTranslate");
    return __available__;
}
// #####################################################################
// # Exports
// #####################################################################

#export TranslateStatus, TranslateRoute, TranslateOptions, TranslateModelInfo, TranslateResult, TranslateGuess, TranslateLanguage, TranslateStats, TranslateModels, TranslateBatchResult, TranslateDetection, TranslateLanguages, translate_get_stats, translate_model_load, translate_model_load_buffer, translate_model_get_info, translate_get_models, translate_text, translate_batch, translate_set_names, translate_detect, translate_get_languages
