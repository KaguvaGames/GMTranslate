// ##### extgen :: Auto-generated file do not edit!! #####

#pragma once
#include "core/GMExtUtils.h"

// Internal function used for fetching dispatched function calls to GML
GMEXPORT double __EXT_NATIVE__GMTranslate_invocation_handler(char* __ret_buffer, double __ret_buffer_length);

// Internal function used for queueing buffers to native code
GMEXPORT double __EXT_NATIVE__GMTranslate_queue_buffer(char* __arg_buffer, double __arg_buffer_length);

GMEXPORT char* __EXT_NATIVE__translate_get_version();
GMEXPORT double __EXT_NATIVE__translate_get_support();
GMEXPORT char* __EXT_NATIVE__translate_get_support_reason();
GMEXPORT char* __EXT_NATIVE__translate_last_error();
GMEXPORT double __EXT_NATIVE__translate_get_stats(char* __ret_buffer, double __ret_buffer_length);
GMEXPORT double __EXT_NATIVE__translate_shutdown();
GMEXPORT double __EXT_NATIVE__translate_model_load(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE__translate_model_load_buffer(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE__translate_model_free(double model);
GMEXPORT double __EXT_NATIVE__translate_model_get_info(double model, char* __ret_buffer, double __ret_buffer_length);
GMEXPORT double __EXT_NATIVE__translate_model_is_ready(double model);
GMEXPORT double __EXT_NATIVE__translate_get_models(char* __ret_buffer, double __ret_buffer_length);
GMEXPORT double __EXT_NATIVE__translate_can(char* from_language, char* to_language);
GMEXPORT double __EXT_NATIVE__translate_text(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE__translate_batch(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE__translate_cancel(double job);
GMEXPORT double __EXT_NATIVE__translate_cancel_all();
GMEXPORT double __EXT_NATIVE__translate_is_active(double job);
GMEXPORT double __EXT_NATIVE__translate_set_names(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE__translate_detect(char* __arg_buffer, double __arg_buffer_length, char* __ret_buffer, double __ret_buffer_length);
GMEXPORT double __EXT_NATIVE__translate_get_languages(char* __ret_buffer, double __ret_buffer_length);
GMEXPORT char* __EXT_NATIVE__translate_get_language_name(char* code);
GMEXPORT double __EXT_NATIVE__translate_cache_set_limit(double bytes);
GMEXPORT double __EXT_NATIVE__translate_cache_clear();

