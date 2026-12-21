/**
 * @function_partial translate_get_version
 * @returns {String}
 * @function_end
 */

/**
 * @function_partial translate_get_support
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial translate_get_support_reason
 * @returns {String}
 * @function_end
 */

/**
 * @function_partial translate_last_error
 * @returns {String}
 * @function_end
 */

/**
 * @function_partial translate_get_stats
 * @returns {Struct.TranslateStats}
 * @function_end
 */

/**
 * @function_partial translate_shutdown
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial translate_model_load
 * @param {String} path
 * @param {Function} [callback]
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial translate_model_load_buffer
 * @param {Buffer} model_data
 * @param {Real} offset
 * @param {Real} size
 * @param {Function} [callback]
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial translate_model_free
 * @param {Real} model
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial translate_model_get_info
 * @param {Real} model
 * @returns {Struct.TranslateModelInfo}
 * @function_end
 */

/**
 * @function_partial translate_model_is_ready
 * @param {Real} model
 * @returns {Bool}
 * @function_end
 */

/**
 * @function_partial translate_get_models
 * @returns {Struct.TranslateModels}
 * @function_end
 */

/**
 * @function_partial translate_can
 * @param {String} from_language
 * @param {String} to_language
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial translate_text
 * @param {String} text
 * @param {String} from_language
 * @param {String} to_language
 * @param {Struct.TranslateOptions} [options]
 * @param {Function} [callback]
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial translate_batch
 * @param {Array[String]} texts
 * @param {String} from_language
 * @param {String} to_language
 * @param {Struct.TranslateOptions} [options]
 * @param {Function} [callback]
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial translate_cancel
 * @param {Real} job
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial translate_cancel_all
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial translate_is_active
 * @param {Real} job
 * @returns {Bool}
 * @function_end
 */

/**
 * @function_partial translate_set_names
 * @param {Array[String]} names
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial translate_detect
 * @param {String} text
 * @param {Array[String]} [likely]
 * @returns {Struct.TranslateDetection}
 * @function_end
 */

/**
 * @function_partial translate_get_languages
 * @returns {Struct.TranslateLanguages}
 * @function_end
 */

/**
 * @function_partial translate_get_language_name
 * @param {String} code
 * @returns {String}
 * @function_end
 */

/**
 * @function_partial translate_cache_set_limit
 * @param {Real} bytes
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial translate_cache_clear
 * @returns {Real}
 * @function_end
 */

/**
 * @struct_partial TranslateOptions
 * @member {Array[String]} [names]
 * @member {Bool} [cache]
 * @struct_end
 */

/**
 * @struct_partial TranslateModelInfo
 * @member {Real} model
 * @member {Bool} ready
 * @member {Real} status
 * @member {String} error_message
 * @member {String} from_language
 * @member {String} to_language
 * @member {String} name
 * @member {String} license
 * @member {String} source
 * @member {Real} memory_bytes
 * @member {Real} load_ms
 * @struct_end
 */

/**
 * @struct_partial TranslateResult
 * @member {Real} job
 * @member {Real} status
 * @member {String} error_message
 * @member {String} text
 * @member {String} original
 * @member {String} from_language
 * @member {String} to_language
 * @member {Real} from_probability
 * @member {Real} route
 * @member {Bool} cached
 * @member {Real} process_ms
 * @struct_end
 */

/**
 * @struct_partial TranslateGuess
 * @member {String} language
 * @member {String} name
 * @member {Real} probability
 * @struct_end
 */

/**
 * @struct_partial TranslateLanguage
 * @member {String} code
 * @member {String} name
 * @member {String} own_name
 * @struct_end
 */

/**
 * @struct_partial TranslateStats
 * @member {Real} models
 * @member {Real} jobs
 * @member {Real} model_bytes
 * @member {Real} cache_texts
 * @member {Real} cache_bytes
 * @struct_end
 */

/**
 * @struct_partial TranslateModels
 * @member {Array[Struct.TranslateModelInfo]} models
 * @struct_end
 */

/**
 * @struct_partial TranslateBatchResult
 * @member {Real} job
 * @member {Real} status
 * @member {String} error_message
 * @member {Array[Struct.TranslateResult]} results
 * @member {Real} process_ms
 * @struct_end
 */

/**
 * @struct_partial TranslateDetection
 * @member {String} language
 * @member {Real} probability
 * @member {Array[Struct.TranslateGuess]} guesses
 * @struct_end
 */

/**
 * @struct_partial TranslateLanguages
 * @member {Array[Struct.TranslateLanguage]} languages
 * @struct_end
 */

/**
 * @enum_partial TranslateStatus
 * @member Ok
 * @member InvalidHandle
 * @member InvalidArgument
 * @member FileNotFound
 * @member LoadFailed
 * @member OutOfMemory
 * @member NotSupported
 * @member Cancelled
 * @member Failed
 * @member NoModel
 * @enum_end
 */

/**
 * @enum_partial TranslateRoute
 * @member None
 * @member Direct
 * @member ViaEnglish
 * @member Same
 * @enum_end
 */

