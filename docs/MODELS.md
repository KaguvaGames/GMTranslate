# Models

A model translates in one direction. English to Spanish and Spanish to English are two files. The models are those of Firefox's own translator,
made by Mozilla: [github.com/mozilla/translations](https://github.com/mozilla/translations).

## Getting one

You need Python 3.8 or newer, nothing else.

```
python tools/get_model.py list                               all directions, with their sizes
python tools/get_model.py en-fr fr-en --out datafiles/translate
python tools/get_model.py en-ru --kind base                  another size, where there is one
```

It downloads the newest released model from Mozilla, checks it, and packs it into one `.gmtr` file. Add that to your included files.

## Which languages

On 2026-12-21 there were 113 directions, all from or to English:

Afrikaans, Albanian, Arabic, Azerbaijani, Basque, Belarusian, Bengali, Bosnian/Croatian/Serbian, Bulgarian, Catalan, Chinese (simplified, traditional), Czech, Danish, Dutch, Estonian,
Finnish, French, Galician, German, Greek, Gujarati, Hebrew, Hindi, Hungarian, Icelandic, Indonesian, Italian, Japanese, Kannada, Korean, Latvian,
Lithuanian, Malay, Malayalam, Marathi, Norwegian, Persian, Polish, Portuguese, Romanian, Russian, Slovak, Slovenian, Spanish, Swedish, Tagalog, Tamil,
Telugu, Thai, Turkish, Uighur, Ukrainian, Urdu, Vietnamese. Not every language has both directions: `list` tells.

**From Spanish to French** there is no model. GMTranslate goes through English by itself when `es-en` and `en-fr` are loaded. It takes twice the time, and
mistakes add up.

## Sizes

| Kind | In the game's files | In memory | Speed |
|---|---|---|---|
| tiny | 13 to 14 MB | about 20 MB | about twice as fast as base-memory |
| base-memory | 23 to 34 MB | 34 MB, Japanese and Chinese 47 | see the table in the README |
| base | 31 to 46 MB | 46 to 65 MB | slowest |

Mozilla publishes one or two kinds for each direction. The tool takes the one that Mozilla marks for every Firefox, unless you say `--kind`.

A game with a chat in five languages needs up to eight files, over 150 MB. Load only the ones of the languages that are in the room, and let
the player download them the first time: see "Downloading a model" in the [guide](GUIDE.md#downloading-a-model).

## How good are they?

Good enough to understand each other in a chat, not good enough to replace a translator for your game's own texts. Measured with 1,000 sentences each
from Tatoeba (chrF, 100 would be the same letters as a person's translation):

| | GMTranslate | Mozilla's own engine with the same model |
|---|---|---|
| English to Spanish | 72.2 | 72.2 |
| English to Turkish | 69.5 | 69.1 |
| English to Japanese | 32.7 | 32.7 |

Japanese numbers can't be compared with the others: fewer letters, more ways to say the same thing.

## Licence

Mozilla's page says: "The model files are distributed under the MPL 2.0 license". For a game that means:

- You may sell the game and keep its code closed.
- **Tell your players where the models come from.** This line in the credits is enough:
  `Translation models by Mozilla, Mozilla Public License 2.0: https://github.com/mozilla/translations`
- Give them the licence's text, or this link: https://mozilla.org/MPL/2.0/
- If you change a model itself (train it further, for example), publish the changed model under the same licence. Packing it into a `.gmtr` file changes only
  the wrapping.

This is how we read the licence. It is not legal advice.

What we don't know: the list of the newest models has no licence written beside each model (we rely on the sentence above), and we didn't check the terms of
the texts that Mozilla trained them with.
