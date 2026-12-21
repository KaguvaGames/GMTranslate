# Hand-over notes

## How it is built

- `src/core`: everything that translates, without platform code and without other libraries.
  - `tl_kernels`: the arithmetic (int8 matrix product and a few loops) for AVX2, SSSE3, ARM, WebAssembly SIMD, and plain C++. The fastest one the
    processor has is chosen at run time. All give the same translations.
  - `tl_model`: reads Mozilla's int8 models (Marian's `.bin` format) and runs them: a transformer encoder and an SSRU decoder, greedy.
  - `tl_spm`: SentencePiece vocabularies. `tl_pack`: the `.gmtr` file.
  - `tl_text`: sentences, and everything that must stay as it is. `tl_detect`: which language. `tl_lang`: names and codes.
  - `tl_host`: the working side: takes commands, sends events. `tl_front`: the game's side: checks every call, keeps the callbacks and the remembered
    texts, and makes sure that each job is answered exactly once.
- `src/native`: the GML functions, the thread (`tl_thread`), files.
- `src/web`: the same two halves on the two sides of a Web Worker. One WebAssembly module, started twice.
- `scripts/GMTranslate_API`, `code_gen` and the function list come from extgen: edit `spec.gmidl` (made by `tools/make_spec.py`), then `bash tools/extgen.sh`. It also runs
  the patches after extgen. Never edit the generated files.
- `tools/gen_project.py` writes the demo project's `.yy` files from what is on disk.

## Building

| | |
|---|---|
| Windows | `tools/windows/tl_build.ps1`. Build and test on another PC: `tools/win_all.sh` |
| Mac | `tools/mac/tl_dylib.sh`, test: `tools/mac/tl_run_mac.sh` |
| iOS | `tools/mac/tl_ios_lib.sh`, test in the simulator: `tools/mac/tl_ios_sim.sh` |
| Linux | `tools/linux_run.sh` (an Ubuntu 22.04 area, so that it also loads there) |
| Android | `tools/mac/tl_android_libs.sh` or `tools/windows/tl_android_libs.ps1`, the app: `tools/windows/tl_android.ps1 -Autotest` |
| HTML5 | `tools/web/build_wasm.sh`, test: `tools/web/run_web.sh` |

The test of Spanish to French needs `en-fr.gmtr`, which is not in the repo: the scripts take it from beside the work folder or from `EXTRA`.

## Why an engine of our own

Mozilla's engine (Bergamot, in `inference/` of mozilla/translations) was tried first: English to Spanish on one core of the same machine. In a browser it
needs a 5.2 MB module, 0.4 to 0.6 s to start, about 380 MB of memory, and made 73 to 85 words a second. It has no build for iOS or Android with today's
tools that we know of, brings several libraries, and is under the MPL.

The models themselves are small and regular, so `tl_model` does only what they need. With the same model it scores the same (docs/MODELS.md), in 0.2 MB, 35 MB
of memory for a model, on every platform from one source. ONNX Runtime (our GMONNX) was not tried after that.

## The word list

Mozilla gives a "lexical shortlist" with each model: for every sentence, only a few hundred likely words are tried. That is twice as fast. But chosen for each
sentence alone, it cost 1 to 3 points of chrF; Bergamot chooses it for a whole group of sentences, so it hurts less there. We try all 32,000 words, always, and
don't ship the list. Tried in between: the 10,000 most frequent words plus the list, 1.3 to 1.6 times faster for up to 0.2 points. Not used: it needs the list.

## Text protection

`tl_text` replaces what must stay by stand-ins that the models copy: `QZ1`, `QZ2` for words, rare numbers for `%d` and complicated numbers. Then it counts them in the
translation. One missing or doubled: again with other stand-ins, also for the plain numbers. Still wrong: only the parts between them are translated.
Tags and emojis at the ends of a sentence are cut off before and put back.

Words of over 60 letters stay as they are: a line of 3,000 times "a" took 22 s before.

## The language detection

Letters that only one language has decide first. For the rest, a table learned from Tatoeba's sentences by `tools/detect/train.py` (41 languages, 15 minutes on two cores;
`tools/detect/fetch.py` gets the sentences): groups of 1 to 4 letters and whole words, hashed into 16,384 rows of 16 small numbers, and one layer on top. 256 KB, most
of the browser's file. Smaller tables were not tried.

## Damaged files

Every part of a `.gmtr` file has a checksum. A file made to do harm could have right checksums, so the reader checks every size as well. On 2026-12-21, 1.4 million damaged packs,
about 1,000 damaged models with right checksums and 240,000 odd texts ran on Linux with clang's address and undefined-behaviour checkers: nothing found.

## Traps found

- The models end some sentences with a "- " at the start, learned from film subtitles. It is removed when the original has none.
- Turkish and Azerbaijani: i, İ, ı, I. Shouted text goes through small letters and back.
- Some models (Japanese, Chinese, Korean) have no scale for one matrix: it is the one of the decoder's word table.
- HTML5: `buffer_load_async` gives a buffer longer than the file. `.gmtr` files know their own length, so what comes after it is ignored.
- GML: `self` inside `{ }` is the new struct. `[#FF0000]` without a space after the bracket is read as a grid accessor.
- macOS shows a question about windows when another game crashed in the same runner: `-ApplePersistenceIgnoreState YES`.
- extgen takes an optional callback only as ``[type_hint = `func?`] callback : gmval``.

## Open

- Real phones: speed, heat, memory pressure.
- Two languages mixed in one text: the whole text counts as one.
- A table of game words ("chest" is always "cofre") is asked for by nobody yet; the stand-ins could carry it.
