// ##### extgen :: Auto-generated file do not edit!! #####

#import <Foundation/Foundation.h>

@interface GMTranslateInternal : NSObject
- (char*)__EXT_NATIVE__translate_get_version;
- (double)__EXT_NATIVE__translate_get_support;
- (char*)__EXT_NATIVE__translate_get_support_reason;
- (char*)__EXT_NATIVE__translate_last_error;
- (double)__EXT_NATIVE__translate_get_stats:(char*)__ret_buffer arg1:(double)__ret_buffer_length;
- (double)__EXT_NATIVE__translate_shutdown;
- (double)__EXT_NATIVE__translate_model_load:(char*)__arg_buffer arg1:(double)__arg_buffer_length;
- (double)__EXT_NATIVE__translate_model_load_buffer:(char*)__arg_buffer arg1:(double)__arg_buffer_length;
- (double)__EXT_NATIVE__translate_model_free:(double)model;
- (double)__EXT_NATIVE__translate_model_get_info:(double)model arg1:(char*)__ret_buffer arg2:(double)__ret_buffer_length;
- (double)__EXT_NATIVE__translate_model_is_ready:(double)model;
- (double)__EXT_NATIVE__translate_get_models:(char*)__ret_buffer arg1:(double)__ret_buffer_length;
- (double)__EXT_NATIVE__translate_can:(char*)from_language arg1:(char*)to_language;
- (double)__EXT_NATIVE__translate_text:(char*)__arg_buffer arg1:(double)__arg_buffer_length;
- (double)__EXT_NATIVE__translate_batch:(char*)__arg_buffer arg1:(double)__arg_buffer_length;
- (double)__EXT_NATIVE__translate_cancel:(double)job;
- (double)__EXT_NATIVE__translate_cancel_all;
- (double)__EXT_NATIVE__translate_is_active:(double)job;
- (double)__EXT_NATIVE__translate_set_names:(char*)__arg_buffer arg1:(double)__arg_buffer_length;
- (double)__EXT_NATIVE__translate_detect:(char*)__arg_buffer arg1:(double)__arg_buffer_length arg2:(char*)__ret_buffer arg3:(double)__ret_buffer_length;
- (double)__EXT_NATIVE__translate_get_languages:(char*)__ret_buffer arg1:(double)__ret_buffer_length;
- (char*)__EXT_NATIVE__translate_get_language_name:(char*)code;
- (double)__EXT_NATIVE__translate_cache_set_limit:(double)bytes;
- (double)__EXT_NATIVE__translate_cache_clear;
- (double)__EXT_NATIVE__GMTranslate_invocation_handler:(char*)__ret_buffer arg1:(double)__ret_buffer_length;
- (double)__EXT_NATIVE__GMTranslate_queue_buffer:(char*)__arg_buffer arg1:(double)__arg_buffer_length;
@end

