# GMTranslate: guide

Contents: [How it works](#how-it-works) · [Models](#models) · [Downloading a model](#downloading-a-model) · [One text](#one-text) ·
[Many texts](#many-texts) · [What stays as it is](#what-stays-as-it-is) · [Finding the language](#finding-the-language) ·
[Remembered translations](#remembered-translations) · [Recipes](#recipes) · [All functions](#all-functions) · [HTML5](#html5) ·
[When something goes wrong](#when-something-goes-wrong)

## How it works

Load a model for each direction you need, ask for translations, get them in a callback. The work happens on a thread of its own (in a browser, in a
Web Worker), so the game goes on. Callbacks run in the game's thread, between two frames, so they may do anything.

Models and jobs are numbers greater than 0. A function that makes one returns the number, or a negative `TranslateStatus`. The others return a
`TranslateStatus`, 0 (`Ok`) when all is well. `translate_last_error()` says in words what was wrong.

Every job gets its callback **exactly once**: with the text, with an error, or with `Cancelled`. A call that was refused has no callback. Any callback
may be `undefined`.

Languages are short codes: `"en"`, `"es"`, `"ja"`, `"zh"` (simplified Chinese), `"zh-hant"` (traditional). `"pt-BR"`, `"es_MX"` and `"zh-TW"` are understood
too, so you can pass `os_get_language()`.

## Models

One `.gmtr` file for each direction. [MODELS.md](MODELS.md) says which languages there are and how to get them with one command.

```gml
// Create
translate_model_load("translate/en-es.gmtr", function(_info)
{
    if (!_info.ready) show_debug_message("no model: " + _info.error_message);
});
translate_model_load("translate/es-en.gmtr", undefined);
```

- You can ask for translations at once. They wait for the models that are loading.
- You don't say which model to use: `translate_text(..., "es", "en", ...)` finds it. For Spanish to French it goes through English when `es-en` and `en-fr`
  are loaded.
- A path is an included file or a full path. For a file your game saved, write `game_save_id + "en-es.gmtr"`.
- `translate_model_load_buffer` takes a buffer instead. It copies the bytes: delete the buffer right after.
- `translate_model_free(model)` gives the memory back. When the game ends, everything is freed by itself.

`translate_model_get_info(model)`, and the callback, give a `TranslateModelInfo`: `model`, `ready`, `status`, `error_message`, `from_language`,
`to_language`, `name`, `license`, `source`, `memory_bytes`, `load_ms`.

## Downloading a model

A model is as big as many whole games, so let players get only the ones they need. Put the `.gmtr` files on your own web space.
(Mozilla's address serves other files, not `.gmtr`, and refuses browsers.)

```gml
// When the player switches the chat translation on
model_file = game_save_id + "es-en.gmtr";
if (file_exists(model_file)) translate_model_load(model_file, undefined);
else request = http_get_file("https://example.com/models/es-en.gmtr", model_file);

// Async - HTTP
if (async_load[? "id"] == request && async_load[? "status"] == 0) translate_model_load(model_file, function(_info)
{
    if (!_info.ready) file_delete(model_file);      // a broken download: every byte is checked while it loads
});
```

In a browser there is nothing to save: `translate_model_load("https://example.com/models/es-en.gmtr", ...)` works, and the browser remembers the file as
your server's cache headers say. If it is another site than the game's, that server must allow it (CORS).

## One text

```gml
translate_text("Where are you?", "en", "es", undefined, function(_r)
{
    if (_r.status == TranslateStatus.Ok) show_debug_message(_r.text);       // ¿Dónde estás?
});
```

A text may have several sentences and lines. At most 1,000,000 bytes; for a chat, a limit of a few hundred letters is wiser, because
a long text holds up the ones after it.

`TranslateResult`:

| Field | |
|---|---|
| `job` | the number that `translate_text` returned |
| `status`, `error_message` | `TranslateStatus.Ok`, or what went wrong |
| `text`, `original` | the translation, and what you gave |
| `from_language`, `to_language` | with `"auto"`: the language that was found |
| `from_probability` | with `"auto"`: how sure that is, 0 to 1 |
| `route` | `TranslateRoute.Direct`, `ViaEnglish`, or `Same`: nothing to do |
| `cached` | it was remembered from before |
| `process_ms` | time for this text, without waiting |

`TranslateOptions` (or `undefined`): `names`, words that stay as they are; `cache`, `false` to neither remember nor use remembered texts.

`translate_cancel(job)` stops a job, also in the middle. Its callback still comes, with `Cancelled`.

## Many texts

```gml
translate_batch(texts, "en", "es", undefined, function(_r)
{
    for (var _i = 0; _i < array_length(_r.results); _i++) labels[_i] = _r.results[_i].text;
});
```

At most 10,000 texts in one batch. The callback comes once, at the end. Each result has a status of its own; the batch's status is `Ok`, or the
first problem. A `translate_text` goes before the rest of a batch: the chat doesn't wait.

## What stays as it is

| | |
|---|---|
| Placeholders | `{name}` `{0}` `%s` `%d` `$gold$` `${gold}` |
| Tags | `[b]` `[/b]` `<color=#ff0000>` `[E]` |
| Names | those in `translate_set_names` and `TranslateOptions.names`; words such as `DragonSlayer99`, `Mateo_77`, `@emma`, `#team` |
| Addresses and commands | `https://...`, `me@example.com`, `/join` |
| Numbers, times | `1,250.75`, `10:30`, `3x`, `25%` |
| Emojis | 😀 ❤️ |
| Line breaks and spaces at the start and end | `\n`, `\r\n` |
| CAPITALS | a shouted sentence comes back shouted |

It works by giving the model a stand-in for each of these and putting the original back. If the model loses one, the sentence is translated again in another
way, and at the end in pieces: nothing gets lost, but the sentence may read less well.

Tell it the names of the players, or a player called Night Queen gets a translated name:

```gml
translate_set_names(["Night Queen", "Shadow Wolf"]);       // whenever somebody comes or goes
```

## Finding the language

`"auto"` as the first language finds it out for each text. A text that is already in the wanted language comes back unchanged, with
`TranslateRoute.Same`. So a chat needs no language settings:

```gml
translate_text(line, "auto", "en", undefined, show_line);
```

Or ask directly. It takes no model, and answers at once:

```gml
var _d = translate_detect("¿Dónde está la llave?", undefined);
show_debug_message(_d.language + " " + string(_d.probability));     // es 1.00
var _d2 = translate_detect("no", ["es", "en"]);                     // languages that are more likely here
```

How often it is right, measured with sentences that it hadn't seen, in 41 languages:

| Letters in the text | Right |
|---|---|
| 1 to 5 | 67 % |
| 6 to 11 | 87 % |
| 12 to 19 | 94 % |
| 20 to 39 | 97 % |

Weak points: Indonesian and Malay, Danish and Norwegian, Portuguese and Galician, and Serbian in Latin letters, which it takes for Croatian. With `"auto"`,
the languages of the loaded models count as more likely, which helps short texts. Greek, Hebrew, Korean, Japanese, Chinese, Thai and others are told by their letters.

## Remembered translations

The same chat lines come again and again ("gg", "hello"). GMTranslate remembers translations in up to 1,000,000 bytes of memory and forgets the ones used
longest ago. `translate_cache_set_limit(0)` switches that off, `translate_cache_clear()` forgets all. Nothing is written to a file.

## Recipes

**A chat where everybody reads their own language.** Send the original over the network. Each player's game translates what it receives:

```gml
function chat_receive(_who, _said)
{
    var _line = { who: _who, said: _said, shown: _said };       // the original until the translation is there
    array_push(chat, _line);
    translate_text(_said, "auto", my_language, undefined, method(_line, function(_r)
    {
        if (_r.status == TranslateStatus.Ok) shown = _r.text;
    }));
}
```

Let the player see the original too, for example when they press the line. A translation can say something else than the person wrote.

**The font.** Translations bring letters your font may not have. Add the ranges to it, or use `font_add` with a font that has them.

**Can I offer this?** `translate_can("ja", "es")` says which route the loaded models allow, `TranslateRoute.None` for none.

## All functions

| Function | |
|---|---|
| `translate_model_load(path, callback)` | a model from a file, returns its number |
| `translate_model_load_buffer(buffer, offset, size, callback)` | a model from a buffer |
| `translate_model_free(model)` | gives its memory back |
| `translate_model_get_info(model)` | `TranslateModelInfo` |
| `translate_model_is_ready(model)` | loaded? |
| `translate_get_models()` | `.models`, an array of `TranslateModelInfo` |
| `translate_can(from, to)` | a `TranslateRoute` |
| `translate_text(text, from, to, options, callback)` | one text, returns the job's number |
| `translate_batch(texts, from, to, options, callback)` | many texts |
| `translate_cancel(job)`, `translate_cancel_all()` | stops one job; stops all and returns how many |
| `translate_is_active(job)` | does it still wait or run? |
| `translate_set_names(names)` | names that always stay |
| `translate_detect(text, likely)` | `TranslateDetection`: `language`, `probability`, `guesses` |
| `translate_get_languages()` | `.languages`: `code`, `name`, `own_name` ("Español") of every language it knows |
| `translate_get_language_name(code)` | "Spanish" |
| `translate_cache_set_limit(bytes)`, `translate_cache_clear()` | remembered translations |
| `translate_get_stats()` | `models`, `jobs` (still working: a finished job's callback can come one frame after it leaves this count), `model_bytes`, `cache_texts`, `cache_bytes` |
| `translate_get_support()`, `translate_get_support_reason()` | can this device do it, and why not |
| `translate_last_error()` | what went wrong last |
| `translate_get_version()` | "1.0.0" |
| `translate_shutdown()` | stops and frees everything. Called by itself at the end of the game |

`TranslateStatus`: `Ok` 0, `InvalidHandle` -1, `InvalidArgument` -2, `FileNotFound` -3, `LoadFailed` -4, `OutOfMemory` -5, `NotSupported` -6, `Cancelled` -7,
`Failed` -8, `NoModel` -9.

## HTML5

- The same functions. The engine is inside `GMTranslate.js`, there is nothing else to include, and the page needs no special headers.
- It needs WebAssembly with SIMD: Chrome and Edge from 2021, Firefox from 2021, Safari from 2023. On an older one `translate_get_support()` is `NotSupported`.
- The browser downloads a model as soon as you load it, 13 to 46 MB each. Don't do that before the player wants it.
- A page whose Content-Security-Policy forbids `blob:` workers or WebAssembly can't run it; the callbacks then say `Failed`.

## When something goes wrong

| What you see | Why |
|---|---|
| `FileNotFound` | not in the included files, or another name. In a browser: also when a server refuses another site |
| `LoadFailed` | the file is damaged or cut short, or not a `.gmtr` file |
| `NoModel` | no loaded model for these languages, also not through English. Models that failed to load don't count |
| `OutOfMemory` | on an old phone or in a browser. All models are freed then; load fewer |
| The text comes back unchanged | it was in the wanted language already (`TranslateRoute.Same`), or has no words |
| A strange translation | short texts without context are hard: "chest" can be a box or a part of the body. Whole sentences work better |
| Names are translated | add them with `translate_set_names` |
