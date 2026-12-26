# GMTranslate

Translates texts in GameMaker on the player's own device: a chat where everybody reads their own language, player-made levels, messages. No internet, no
account, no cost per word, and **no text ever leaves the device**. Every function starts with `translate_`.

- **Windows, macOS, Linux and HTML5,** with the same functions. Android and iOS too: the self-test passes on a real Pixel 9 and iPhone 13.
- **Over 50 languages,** with the models of Firefox's translator. Between two languages without a direct model it goes through English by itself.
- **Fast enough for chat:** a line takes 7 to 50 ms on a computer, and the game keeps drawing.
- **Made for games:** `{name}`, `%d`, `[b]`, player names, numbers, links, emojis and line breaks stay as they are.
- **Finds out the language** of a text, also without any model.
- One text or 10,000 in a batch, cancelling, remembered translations, clear errors.

![A chat in two languages](docs/pictures/chat.png)

## When to use it

**A good choice for:**

- Chat where each player reads their own language, on the device itself, with no text sent to anybody.
- Games for computers and the web: a chat line takes 28 to 46 ms on our Windows PC, and names and {placeholders} are kept.

**Better with something else:**

- The game's own menus and story: have a person translate them, because a machine's mistakes look bad there.
- Games only for phones: YoYo's free GMEXT-MLKit keeps the game small, because the phone downloads the languages it needs.
- Very small downloads: each direction of a language pair adds 13 to 46 MB, in the game or as a later download.

## Quick start

```gml
// Create
translate_model_load("translate/es-en.gmtr", undefined);        // Spanish to English
translate_set_names(["DragonSlayer99", "Rose"]);                // the players: never translated

// When a chat line arrives, in whatever language
translate_text("¡Hola {name}! ¿Jugamos otra partida?", "auto", "en", undefined, function(_r)
{
    if (_r.status == TranslateStatus.Ok) show_debug_message(_r.text);       // Hello {name}! Should we play another game?
    else show_debug_message(_r.error_message);
});
```

Everything is freed by itself when the game ends. [docs/GUIDE.md](docs/GUIDE.md) has all functions and recipes, [docs/MODELS.md](docs/MODELS.md) the languages and how
to get their models.

## Is it the right one for you?

**Making a game only for phones? Look at YoYo's [GMEXT-MLKit](https://github.com/YoYoGames/GMEXT-MLKit) first.** It is free, made by GameMaker's makers, and uses Google's
ML Kit on Android and iOS. The game stays small, because the phone downloads the languages when they are needed.

| | GMTranslate | GMEXT-MLKit 2.0.2 |
|---|---|---|
| Windows, macOS, Linux, HTML5 | yes | no |
| Android, iOS | yes, tried on an iPhone 13 and a Pixel 9 | yes, that is what it is for |
| Size in the game | 13 to 46 MB for each direction, or your game downloads them | small; Google's servers give the models, over Wi-Fi |
| First use without internet | yes, with the models in the game | no |
| Placeholders, names, tags kept; batches, cancel, memory | yes | no |
| Finds out the language | yes, 41 languages and those with letters of their own | yes, more of them |
| Sends usage numbers | nothing, to nobody | Google collects some, your privacy text must say so |

Both fit in one project. **For the texts of the game itself** (menus, story) take a localisation tool and a human translator: a machine's mistakes are funny in a chat
and embarrassing in a menu.

## Adding it to a game

1. Copy the extensions `GMTranslate` and `ExtensionCore`, and the scripts `GMTranslate_API`, `GMTranslate_Tools`, `ExtensionCore_api` and `ExtensionCore_exports`.
2. Get models: `python tools/get_model.py es-en en-es --out datafiles/translate`, and add the files to the included files. Or let the player download them, see
   the guide.
3. Credits, see below.

The demo comes with English to Spanish and Spanish to English.

## What you must put in the credits

```
Uses GMTranslate by Kaguva Games
Translation models by Mozilla, Mozilla Public License 2.0: https://github.com/mozilla/translations
Language detection made with sentences from tatoeba.org (CC-BY 2.0 FR)
```

and the text of [LICENSE-THIRD-PARTY.txt](LICENSE-THIRD-PARTY.txt), in the game or beside it.

**About the MPL 2.0:** it covers only the models. Your game stays closed and can be sold. You must tell players where the models come from (the line above) and, if
you change a model itself, publish the changed one. The engine is our own code, not Mozilla's. More in [docs/MODELS.md](docs/MODELS.md#licence).

## Status

Tested on 2026-12-21 with GameMaker runtime 2024.14.4.268 and the demo's self-test, which also presses every button of the demo. All platforms gave the same translations,
letter for letter.

| Platform | Tested on | Checks passed / failed | A chat line | Words a second | Loading a model |
|---|---|---|---|---|---|
| Windows x64 | Windows 10 PC | 163 / 0 | 28 to 41 ms | 200 to 280 | 0.4 s |
| macOS, Apple chip | Mac mini M1 | 163 / 0 | 7 to 9 ms | 860 to 1150 | 0.3 s |
| Linux x64 | Ubuntu 24.04 in a virtual machine | 163 / 0 | 46 ms | 170 | 0.7 s |
| HTML5 | Edge on the Windows PC | 163 / 0 | 46 ms | 170 | 0.6 s |
| HTML5 | Edge on a slower laptop | 163 / 0 | 118 ms | 70 | 0.9 s |
| Android arm64 | Android 15 emulator on the Mac mini | 158 / 0, without the French model | the emulator says nothing about a phone | | |
| iOS | iOS 27 simulator on the Mac mini | 163 / 0 | the simulator says nothing about a phone | | |
| iOS | real iPhone 13 (2026-12-22) | 158 / 0, without the French model | 7 ms | 1180 | 0.3 s |
| Android arm64 | real Pixel 9, Android 17 (2026-12-22) | 158 / 0, without the French model | 16 ms | 500 | 0.3 s |

Speed is for short chat lines, English to Spanish (base-memory), one text after the other on one thread. Sizes: the extension is 0.6 MB on Windows, 0.8 MB on Linux, 1.3 MB on a Mac, and 0.3 MB in a browser (compressed). One loaded
direction takes 20 to 60 MB of memory (English to Spanish 34 MB).

## Not tried

- **Heat and battery on a phone** during long chats: the iPhone 13 and the Pixel 9 ran the self-test only.
- An Intel Mac and the 32-bit Android library: built, not run.
- Safari and Firefox.
- Most languages. Models for English, Spanish, French, Turkish, Japanese, German, Russian, Arabic, Chinese, Korean, Portuguese, Hindi, Serbian were run; the others have the same format.
- A chat with real players. The quality was measured with sentences from Tatoeba, not with slang and typing mistakes.
- Typing in the demo with a real keyboard or a phone's keyboard: the self-test puts the texts in by itself.
- Models from a web address (the guide's "Downloading a model"): the tests loaded them from the game's files and from a buffer.
- Together with other extensions in one game. No names of the engine can be seen from outside the library.

## Good to know

- **It makes mistakes,** more with very short texts, slang and typing errors. In the demo, the button text "Quit" becomes "Dejar de fumar": to stop
  smoking. Let players see the original.
- A placeholder is never lost, but sometimes stands in another place: "Ich habe {0} Münzen gefunden" came back with the {0} at the end.
- It translates insults too. It is not a filter.
- Every model has English on one side. Spanish to French needs two models and takes twice the time.
- In a browser the model is a download of its own.
- Building from the sources: [docs/HANDOFF.md](docs/HANDOFF.md).

## Support

GMTranslate is free, also in games that you sell (see the licence). If it helps your game, you can support Kaguva Games
on Ko-fi: https://ko-fi.com/kaguva. Tips pay for new extensions and test devices. They are never required.
