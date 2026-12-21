// ##### extgen :: Auto-generated file do not edit!! #####

#import "GMTranslateInternal_ios.h"
#import "native/GMTranslateInternal_exports.h"
#import <objc/runtime.h>


extern "C" const char* extOptGetString(char* _ext, char* _opt);

// Adapter: matches const signature expected by the C++ API
static const char* ExtOptGetString(const char* ext, const char* opt)
{
    return extOptGetString(const_cast<char*>(ext), const_cast<char*>(opt));
}

static BOOL GMIsSubclassOf(Class cls, Class base)
{
    for (Class c = cls; c != Nil; c = class_getSuperclass(c)) {
        if (c == base) return YES;
    }
    return NO;
}

static void GMInjectSelectorsIntoSubclass(Class subclass, Class base)
{
    // Build set of methods already defined on subclass
    unsigned subCount = 0;
    Method *subList = class_copyMethodList(subclass, &subCount);

    CFMutableSetRef owned = CFSetCreateMutable(kCFAllocatorDefault, 0, NULL);
    for (unsigned i = 0; i < subCount; ++i) {
        CFSetAddValue(owned, method_getName(subList[i]));
    }

    // Walk base class methods
    unsigned baseCount = 0;
    Method *baseList = class_copyMethodList(base, &baseCount);

    for (unsigned i = 0; i < baseCount; ++i) {
        SEL sel = method_getName(baseList[i]);
        const char *name = sel_getName(sel);

        // Only inject extension selectors (methods prefixed with __EXT_NATIVE__)
        if (!name || strncmp(name, "__EXT_NATIVE__", 13) != 0) continue;

        // Add only if subclass doesn't already have it
        if (!CFSetContainsValue(owned, sel)) {
            IMP imp = method_getImplementation(baseList[i]);
            const char *types = method_getTypeEncoding(baseList[i]);
            if (class_addMethod(subclass, sel, imp, types)) {
                CFSetAddValue(owned, sel);
            }
        }
    }

    if (subList) free(subList);
    if (baseList) free(baseList);
    if (owned) CFRelease(owned);
}

@implementation GMTranslateInternal

+ (void)load
{
    // Find all loaded classes
    int num = objc_getClassList(NULL, 0);
    if (num <= 0) return;

    Class *classes = (Class *)malloc(sizeof(Class) * (unsigned)num);
    num = objc_getClassList(classes, num);

    Class base = [GMTranslateInternal class];

    for (int i = 0; i < num; ++i) {
        Class cls = classes[i];
        if (cls == base) continue;

        // We only care about direct or indirect subclasses
        if (GMIsSubclassOf(cls, base)) {
            GMInjectSelectorsIntoSubclass(cls, base);
        }
    }

    free(classes);

    gm::details::GMRTRunnerInterface ri{};
    ri.ExtOptGetString = &ExtOptGetString;
    GMExtensionInitialise(&ri, sizeof(ri));
}

- (char*)__EXT_NATIVE__translate_get_version
{
    return __EXT_NATIVE__translate_get_version();
}
- (double)__EXT_NATIVE__translate_get_support
{
    return __EXT_NATIVE__translate_get_support();
}
- (char*)__EXT_NATIVE__translate_get_support_reason
{
    return __EXT_NATIVE__translate_get_support_reason();
}
- (char*)__EXT_NATIVE__translate_last_error
{
    return __EXT_NATIVE__translate_last_error();
}
- (double)__EXT_NATIVE__translate_get_stats:(char*)__ret_buffer arg1:(double)__ret_buffer_length
{
    return __EXT_NATIVE__translate_get_stats(__ret_buffer, __ret_buffer_length);
}
- (double)__EXT_NATIVE__translate_shutdown
{
    return __EXT_NATIVE__translate_shutdown();
}
- (double)__EXT_NATIVE__translate_model_load:(char*)__arg_buffer arg1:(double)__arg_buffer_length
{
    return __EXT_NATIVE__translate_model_load(__arg_buffer, __arg_buffer_length);
}
- (double)__EXT_NATIVE__translate_model_load_buffer:(char*)__arg_buffer arg1:(double)__arg_buffer_length
{
    return __EXT_NATIVE__translate_model_load_buffer(__arg_buffer, __arg_buffer_length);
}
- (double)__EXT_NATIVE__translate_model_free:(double)model
{
    return __EXT_NATIVE__translate_model_free(model);
}
- (double)__EXT_NATIVE__translate_model_get_info:(double)model arg1:(char*)__ret_buffer arg2:(double)__ret_buffer_length
{
    return __EXT_NATIVE__translate_model_get_info(model, __ret_buffer, __ret_buffer_length);
}
- (double)__EXT_NATIVE__translate_model_is_ready:(double)model
{
    return __EXT_NATIVE__translate_model_is_ready(model);
}
- (double)__EXT_NATIVE__translate_get_models:(char*)__ret_buffer arg1:(double)__ret_buffer_length
{
    return __EXT_NATIVE__translate_get_models(__ret_buffer, __ret_buffer_length);
}
- (double)__EXT_NATIVE__translate_can:(char*)from_language arg1:(char*)to_language
{
    return __EXT_NATIVE__translate_can(from_language, to_language);
}
- (double)__EXT_NATIVE__translate_text:(char*)__arg_buffer arg1:(double)__arg_buffer_length
{
    return __EXT_NATIVE__translate_text(__arg_buffer, __arg_buffer_length);
}
- (double)__EXT_NATIVE__translate_batch:(char*)__arg_buffer arg1:(double)__arg_buffer_length
{
    return __EXT_NATIVE__translate_batch(__arg_buffer, __arg_buffer_length);
}
- (double)__EXT_NATIVE__translate_cancel:(double)job
{
    return __EXT_NATIVE__translate_cancel(job);
}
- (double)__EXT_NATIVE__translate_cancel_all
{
    return __EXT_NATIVE__translate_cancel_all();
}
- (double)__EXT_NATIVE__translate_is_active:(double)job
{
    return __EXT_NATIVE__translate_is_active(job);
}
- (double)__EXT_NATIVE__translate_set_names:(char*)__arg_buffer arg1:(double)__arg_buffer_length
{
    return __EXT_NATIVE__translate_set_names(__arg_buffer, __arg_buffer_length);
}
- (double)__EXT_NATIVE__translate_detect:(char*)__arg_buffer arg1:(double)__arg_buffer_length arg2:(char*)__ret_buffer arg3:(double)__ret_buffer_length
{
    return __EXT_NATIVE__translate_detect(__arg_buffer, __arg_buffer_length, __ret_buffer, __ret_buffer_length);
}
- (double)__EXT_NATIVE__translate_get_languages:(char*)__ret_buffer arg1:(double)__ret_buffer_length
{
    return __EXT_NATIVE__translate_get_languages(__ret_buffer, __ret_buffer_length);
}
- (char*)__EXT_NATIVE__translate_get_language_name:(char*)code
{
    return __EXT_NATIVE__translate_get_language_name(code);
}
- (double)__EXT_NATIVE__translate_cache_set_limit:(double)bytes
{
    return __EXT_NATIVE__translate_cache_set_limit(bytes);
}
- (double)__EXT_NATIVE__translate_cache_clear
{
    return __EXT_NATIVE__translate_cache_clear();
}
- (double)__EXT_NATIVE__GMTranslate_invocation_handler:(char*)__arg_buffer arg1:(double)__arg_buffer_length
{
    return __EXT_NATIVE__GMTranslate_invocation_handler(__arg_buffer, __arg_buffer_length);
}
- (double)__EXT_NATIVE__GMTranslate_queue_buffer:(char*)__arg_buffer arg1:(double)__arg_buffer_length
{
    return __EXT_NATIVE__GMTranslate_queue_buffer(__arg_buffer, __arg_buffer_length);
}
@end

