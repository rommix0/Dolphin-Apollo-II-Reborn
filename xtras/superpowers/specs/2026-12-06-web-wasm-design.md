# The browser demo: apollo2 as WebAssembly (design)

## Intent

Let anyone hear the Apollo 2 from a web page: type text, pick the voice, synth and prosody, listen or save a WAV. The
page sits on rommix0.github.io next to the Glottis and Prose 2000 demos and follows the Prose 2000 one: a plain
`index.html` and one `.wasm`, no Emscripten, no JS framework.

## Goals and non-goals

- Goals: the same C as `apollo2.exe` (`render_text_native`), the three synths, voice a/b, prosody 0-7, the device's
  `@` commands in the text, 10 kHz audio played as is (the browser's AudioContext resamples on output; the samples
  are not), Save WAV.
- Non-goals: live serial streaming, the oracle, the ROM, `--hyp` and `--stream raw`.
- Anti-goal: touching the product build. `build.bat` lists its source folders, so `src/web` stays out of
  `apollo2.exe`, the goldens and the suites.

## Approaches

1. **clang `--target=wasm32` with a small freestanding libc of our own (chosen).** The installed clang 19 and
   `wasm-ld` build it; `Math` functions come from JS. The firmware's `setjmp`/`longjmp` trap needs clang's
   wasm-exception-handling SjLj (`-mllvm -wasm-enable-sjlj`) and three runtime helpers.
2. Emscripten: a libc and SjLj for free, but a new toolchain to install and a JS glue file; Prose 2000 did without.
3. wasi-sdk: a real libc, but a download and still WASI imports to stub in the browser.

## Design

- `src/web/apollo2_web.c`: exports `web_text()` (a 1501-byte buffer JS writes the NUL-terminated text into),
  `web_speak(voice, synth, prosody)` (samples made, or -1 bad text, -2 firmware fault, -3 cycle limit),
  `web_pcm()` and `web_unmodelled()` (the board logged accesses it does not model: the CLI's exit 5).
- `src/web/libc/`: the headers the product includes (`stdio.h`, `stdlib.h`, `string.h`, `math.h`, `assert.h`,
  `setjmp.h`) and `libc.c`: a bump allocator reset by each `web_speak` (nothing the product mallocs outlives a run),
  `snprintf` for `%s`/`%d`, `fprintf` dropped, string functions, the SjLj helpers. `cos`, `sin`, `acos`, `exp`, `pow`
  and `log10` are imported from JS `Math`; `sqrt`, `floor`, `lrint`, `fmin`, `fmax` are wasm instructions.
- `src/web/build.sh` builds `build/web/apollo2.wasm`; `src/web/check.mjs` renders texts in Node and compares them
  with `apollo2.exe -o` WAVs sample for sample.
- `rommix0.github.io/apollo2/index.html`: the page; README and `index.md` link it.

## Left to the builder

The page's example texts, wording and layout (the Prose 2000 page's style).
