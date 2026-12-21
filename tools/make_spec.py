"""Writes spec.gmidl from a short description, so that the long property lines stay right.   python tools/make_spec.py"""
import re
out=[]
def o(s=""): out.append(s)
def cls(name, about, fields):
    o(); o("// "+about.replace("\n","\n// ")); o("[global]"); o("class `[[%s]]` prototype Object"%name); o("{")
    for f in fields:
        t,n,*c=f
        if c: o("    // "+c[0].replace("\n","\n    // "))
        if t.endswith("]") or t[0].isupper() or t.endswith("?"):
            o("    [field, type_hint = `%s`]"%t); o("    property %s : gmval { get; set; }"%n)
        else: o("    [field] property %s : %s { get; set; }"%(n,t))
    o("}")
def fn(sig, about, hint=None):
    o(); o("// "+about.replace("\n","\n// ")); o("[global, bind = typed_gml%s]"%(", type_hint = `%s`"%hint if hint else "")); o("function "+sig+";")
def enum(name, about, items):
    o(); o("// "+about); o("[global, bind = typed_gml]"); o("enum %s : int32"%name); o("{")
    for i,(n,v,*c) in enumerate(items): o("    %s = %d%s%s"%(n,v,"," if i<len(items)-1 else "", "    // "+c[0] if c else ""))
    o("}")
def head(s): o(); o("// "+"-"*115); o("// "+s); o("// "+"-"*115)
o("[gml_api]"); o("module GMTranslate;"); o()
o("""// GMTranslate: translates texts on the player's device, offline, with the models of Firefox Translations.
//
// 1. Load a model (one .gmtr file for each direction, made by tools/get_model.py) with translate_model_load.
// 2. translate_text or translate_batch; the answer comes through a callback. From Spanish to French without a model for it, it goes
//    through English when es-en and en-fr are loaded.
// 3. "auto" as the first language finds it out. A text that is already in the wanted language comes back unchanged.
//
// Names, {placeholders}, %d, [tags], links, emojis, numbers and line breaks stay as they are. No text leaves the device.
// Everything that takes time runs outside the game's thread. Models and jobs are numbers > 0. Functions that create one return the
// number or a negative TranslateStatus; the others return a TranslateStatus (Ok = 0). translate_last_error() says in words what went wrong.""")

head("Enums")
enum("TranslateStatus","What a function or a callback answers",[("Ok",0),("InvalidHandle",-1,"not a model or a running job"),("InvalidArgument",-2),("FileNotFound",-3),("LoadFailed",-4,"damaged, cut short, or not a .gmtr file"),
  ("OutOfMemory",-5),("NotSupported",-6,"this browser or platform can't do it"),("Cancelled",-7),("Failed",-8,"the browser stopped the translator"),("NoModel",-9,"no loaded model for these languages")])
enum("TranslateRoute","How a text gets from one language to another",[("None",0,"not possible with the loaded models"),("Direct",1),("ViaEnglish",2,"two models, one after the other"),("Same",3,"nothing to do: the right language already, or no words in it")])

head("Options. Every field may be left out")
cls("TranslateOptions","For a translation",[
 ("string[]?","names","Words that stay as they are, such as player names. Added to those of translate_set_names"),
 ("bool?","cache","Remember the answer, and take remembered ones. Default true")])

head("Results")
cls("TranslateModelInfo","A model",[
 ("int32","model"),("bool","ready","Loaded: it can translate"),("int32","status","TranslateStatus"),("string","error_message"),
 ("string","from_language"),("string","to_language"),("string","name","Mozilla's name for its size: \"tiny\", \"base-memory\"..."),
 ("string","license","For your credits: \"MPL-2.0\""),("string","source","Where it comes from"),
 ("real","memory_bytes"),("real","load_ms")])
cls("TranslateModels","For translate_get_models",[("TranslateModelInfo[]","models")])
cls("TranslateResult","One translated text",[
 ("int32","job"),("int32","status","TranslateStatus"),("string","error_message"),("string","text","The translation"),("string","original"),
 ("string","from_language","With \"auto\": what was found. \"\": no words in the text"),("string","to_language"),
 ("real","from_probability","With \"auto\": how sure that is, 0 to 1. Otherwise 1"),
 ("int32","route","TranslateRoute"),("bool","cached","It was remembered from before"),("real","process_ms","Without waiting for other jobs")])
cls("TranslateBatchResult","For translate_batch",[
 ("int32","job"),("int32","status","Ok, or the first problem of the results"),("string","error_message"),("TranslateResult[]","results","In the order of the texts, each with its own status"),("real","process_ms")])
cls("TranslateGuess","A language that a text could be in",[("string","language","\"es\""),("string","name","\"Spanish\""),("real","probability","0 to 1")])
cls("TranslateDetection","For translate_detect",[("string","language","The best guess, or \"\" when there are no words"),("real","probability"),("TranslateGuess[]","guesses","At most five, the best first")])
cls("TranslateLanguage","A language",[("string","code"),("string","name","In English"),("string","own_name","As its speakers write it")])
cls("TranslateLanguages","For translate_get_languages",[("TranslateLanguage[]","languages")])
cls("TranslateStats","How much is in use",[("int32","models"),("int32","jobs"),("real","model_bytes"),("int32","cache_texts"),("real","cache_bytes")])

head("Library")
fn("translate_get_version() : string","Version of this extension")
fn("translate_get_support() : int32","Ok, or NotSupported in a browser without WebAssembly SIMD (before 2023)")
fn("translate_get_support_reason() : string","\"\", or in words why not")
fn("translate_last_error() : string","What went wrong last, in words")
fn("translate_get_stats() : gmval","How much is in use","TranslateStats")
fn("translate_shutdown() : int32","Cancels everything and frees everything. GameMaker calls it when the game ends; after it, everything can be used again")

head("Models")
fn("translate_model_load(path : string, [type_hint = `func?`] callback : gmval) : int32","Loads a .gmtr file: an included file, one in the game's save folder, or in a browser also an https address. Returns its number at once;\ncallback(info) gets a TranslateModelInfo when it is loaded or failed. Translations can be asked for right away: they wait")
fn("translate_model_load_buffer([type_hint = buffer] model_data, offset : int32, size : int32, [type_hint = `func?`] callback : gmval) : int32","The same from a buffer, for a model that was downloaded or packed. The buffer can be deleted right after the call")
fn("translate_model_free(model : int32) : int32","Frees a model's memory. Jobs that were asked for before still finish")
fn("translate_model_get_info(model : int32) : gmval","What is known about a model","TranslateModelInfo")
fn("translate_model_is_ready(model : int32) : bool","Is it loaded?")
fn("translate_get_models() : gmval","All models","TranslateModels")
fn("translate_can(from_language : string, to_language : string) : int32","A TranslateRoute: can the models that are loaded now do this?")

head("Translating")
fn("translate_text(text : string, from_language : string, to_language : string, [type_hint = `TranslateOptions?`] options : gmval, [type_hint = `func?`] callback : gmval) : int32","Translates one text: a chat line or a few paragraphs. Languages are codes such as \"en\", \"es\", \"zh-hant\"; from_language can be \"auto\".\nReturns the job's number. callback(result) gets a TranslateResult, exactly once, also after an error or a cancel")
fn("translate_batch([type_hint = `string[]`] texts : gmval, from_language : string, to_language : string, [type_hint = `TranslateOptions?`] options : gmval, [type_hint = `func?`] callback : gmval) : int32","Translates many texts, at most 10,000 and 1,000,000 bytes. callback(result) gets one TranslateBatchResult at the end.\ntranslate_text goes first: a long batch doesn't hold up the chat")
fn("translate_cancel(job : int32) : int32","Stops a job. Its callback still comes, with TranslateStatus.Cancelled")
fn("translate_cancel_all() : int32","Stops all jobs. Returns how many")
fn("translate_is_active(job : int32) : bool","Does this job still wait or run?")
fn("translate_set_names([type_hint = `string[]`] names : gmval) : int32","Names that every translation keeps, such as those of the players in the room. Replaces the list from before")

head("Languages")
fn("translate_detect(text : string, [type_hint = `string[]?`] likely : gmval) : gmval","Which language is it? At once, without a model. `likely` (or undefined): codes to prefer when a short text leaves it open","TranslateDetection")
fn("translate_get_languages() : gmval","All languages this extension has names for. Whether one can be translated depends on the models","TranslateLanguages")
fn("translate_get_language_name(code : string) : string","\"es\" -> \"Spanish\". \"\": not known")

head("Remembered translations")
fn("translate_cache_set_limit(bytes : real) : int32","Memory for remembered translations. Default 1,000,000 bytes. 0: remember nothing")
fn("translate_cache_clear() : int32","Forgets them")

import pathlib
pathlib.Path(__file__).resolve().parents[1].joinpath('source/GMTranslate_gml/extensions/GMTranslate/source/spec.gmidl').write_text('\n'.join(out)+'\n',encoding='utf-8',newline='\n')
