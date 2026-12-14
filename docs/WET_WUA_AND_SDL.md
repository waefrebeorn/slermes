<!-- PARITY:AUTO -->
| PORTED  | 21,544 / 50,359 (42.8%) |
| REAL_GAP| 28,773 (57.1%) — no N/A |
|  ├ DA-4 stubs | 212 |
|  └ Genuine gaps | 28,561 |
| PARTIAL | 42 (0.1%) |
| BOOTLEG | 8 |
| **Watercup** | 5,928 PASS / 8,909 (66.5%) · 1239/2354 ported match · INFORMATIVE 1234/1563 · 791 placeholder-only gates are not evidence · 971/5187 gap mismatch |
**Phase (v673):** PORT phase

**Upstream sync:** 0 ahead / 0 behind (last merge no upstream remote configured (origin only))

_Generated 2026-12-14T09:49:22Z from live scanner + watercup oracle — do not edit by hand._
<!-- /PARITY:AUTO -->

# .WET and WUA: what they are, and what they mean for SDL2

Pulled and read at `git clone --recurse-submodules https://github.com/waefrebeorn/WET.git`
(WET `main`, submodule `externals/wua` at `bf39a263`). Both are **work in progress**; this note
records what exists today so the SDL2 replacement is planned against the real API rather than
against the README's ambitions.

## What is actually there

**WET** — C11 widget framework, ~4,700 lines across twelve files.

- `WetApp` owns the widget tree, focus, and the render pass. Layout is a real measure/arrange pass
  (the WPF model): a panel asks each child for its desired size, then hands out rects. Panels:
  `stack`, `dock`, `canvas`, `grid`.
- Controls: label, button, textbox, checkbox, listbox, progress, slider, groupbox, and the canvas.
  Each has typed accessors (`wet_label_set_text`, `wet_checkbox_checked`, ...).
- Events: `WET_EVENT_CLICK`, `DBLCLICK`, `CHANGE`, `TEXTCHANGED`, `SELECT`, `FOCUS`, `BLUR`,
  `KEYDOWN`, `KEYUP`, `MOUSEDOWN`, `MOUSEUP`, `MOUSEMOVE`, `PAINT`.
- Input enters through exactly two calls: `wet_app_pointer(app, kind, x, y, button)` and
  `wet_app_key(app, kind, key, mods)`. A click is MOUSEDOWN followed by MOUSEUP — a host that sends
  only MOUSEDOWN never reaches a control's click handler.
- The Lua binding is optional at link time: `WetLua` carries a dispatch pointer, and with it NULL
  the framework is pure C.

**The rendering contract is six functions.** `vbe_interface.h` declares exactly:

```c
void vbe_clear(uint32_t color);
void vbe_fill_rect(int x, int y, int w, int h, uint32_t color);
void vbe_rect(int x, int y, int w, int h, uint32_t color);
void vbe_hline(int x1, int x2, int y, uint32_t color);
void vbe_draw_text(int x, int y, const char *s, uint32_t color, int scale);
int  vbe_text_width(const char *s, int scale);
```

That is the whole backend surface. `wet_render.c` clips and calls through it; it includes no kernel
header. `hosted/vbe_shim.c` is a 30-line memory-framebuffer implementation that exists only so
WET's own suites run without an OS — it is never compiled into a product.

**WUA** — an independent Lua-compatible interpreter in C11 (`wb_lv_new`, `wb_lv_run`, `wb_lv_pcall`,
`wb_lv_call_multi`, arena/lexer/parser/eval/stdlib/coroutines). WET's binding
(`wet_lua_new` / `wet_lua_run` / `wet_lua_dispatch`) drives it. WUA is where the scripted surface
comes from; it is not a UI layer.

## What they do NOT provide

Neither one creates a window, reads the OS's input queue, or has a font.

- `vbe_draw_text` / `vbe_text_width` are supplied by the **backend**, not by WET. On WuBuOS that is
  the kernel's `vbe.c` with its 8×16 bitmap font; WET itself carries no glyphs.
- There is no `SDL_CreateWindow` equivalent, no event loop, no TTF equivalent.

So "WET replaces SDL2" is true at the **widget and layout** level and false at the **window, input
and text** level. The window and event loop have to come from the platform.

## What slermes actually uses SDL2 for

`src/gui_core.c` (674 lines) and `src/main.c` (595 lines) are the only SDL users: 36 symbols —
one window with `SDL_RENDERER_SOFTWARE`, a software renderer (`SDL_RenderDrawPoint/Line/Rect`,
`FillRect`, `Clear`, `Present`), one texture from a surface, `SDL_PollEvent` over QUIT, mouse
motion/buttons, mouse wheel, text input, window resize, and `SDL_ttf` for real UTF-8 text
(`TTF_OpenFont`, `TTF_RenderUTF8*`, `TTF_SizeUTF8`, `TTF_FontHeight`).

## The honest replacement shape

SDL2 leaves in two separable pieces, and only one of them is WET's business:

1. **Host layer (Win32, ours).** `CreateWindowExW` + a `WM_*` loop feeding `wet_app_pointer` /
   `wet_app_key` / `wet_app_resize`; a `BITMAPINFO` DIB section and `StretchDIBits` to present.
   This is the same shape the C11 curses layer already uses: take the platform's own API, keep the
   model above it. It replaces SDL's window, input and software renderer directly, and does not
   depend on WET landing.
2. **Widget layer (WET, WIP).** Once the host exists, the six `vbe_*` calls are the whole seam, and
   the ad-hoc drawing in `gui_core.c` can become a widget tree — or a `.wet` applet run through
   `wet_lua_*` when the Lua leg is wanted.

Text is the one genuinely missing piece: `gui_core.c` draws sized UTF-8 with TTF, while the `vbe_*`
contract renders at a `scale` from a bitmap font. A Win32 backend can use GDI (`TextOutW` /
`SetTextCharacterExtra`) for scaled UTF-8 today, and a glyph rasterizer of our own later, without
changing the contract.

## Status of the two repos

- WET builds its own two suites (`make test`: `test_wet`, `test_wet_lua`) and is consumed by WuBuOS
  at `src/gui/wet`. It is usable as a submodule today, but it is pre-1.0: the control set and the
  proxy surface are still moving.
- WUA is at `bf39a263`; WET's README pins behaviours that have already changed once (the `nout`
  return of `wb_lv_pcall`, coroutines on non-Windows hosts), so pin the submodule commit rather
  than tracking `main`.

Neither is a dependency slermes may take on speculatively: the SDL2 window has to be replaced by a
host regardless, and that work is useful whether or not the WET leg ever lands.

## Measured on this machine (not read off the README)

Cloned `waefrebeorn/WET` with `--recurse-submodules` (WUA at `bf39a263`) into scratch and built it
with the winlibs gcc on Windows:

| Suite | Result |
|---|---|
| `build/test_wet.exe` (framework only, stubbed VBE) | **76 checks, 0 failed** |
| `build/test_wet_lua.exe` (framework + WUA) | **45 checks, 0 failed** |

So both suites are green on Windows, not only under WuBuOS's build.

A language probe (`lua_probe.c`, throwaway) ran 27 separate chunks through WET's own
`wet_lua_new` / `wet_lua_run`: arithmetic and concatenation, `//`, all bitwise operators,
`string.format`/`gsub`/`gmatch`/`byte`/`char`/`rep`/`find`/`pack`, `table.sort`/`unpack`/`concat`,
`pcall` + `error`, metatables (`__index`, `__add`), closures with upvalues, varargs, multiple
returns, `goto`, **coroutines**, `pairs`/`ipairs`, `math`, `os.time`, `load`, `select('#', ...)` and
the `utf8` library. **All 27 pass.** The interpreter is not the weak part.

The widget surface answers the question that matters for hosting:

- Constructors: `label button textbox checkbox listbox progress slider separator groupbox image
  stack dock canvas grid` — as `wet.<name>{...}` and as bare names.
- Functions: `wet.applet create attach detach find messagebox theme themes`.
- `wet.applet{...}` is a **statement**: it returns nil, so the applet is reached through `wet.find`
  afterwards, not from a return value.
- `wet.theme(name)` is a **setter with no getter** — `wet.theme()` raises "wet.theme needs a name".
  Five themes exist: light, win98, xp, wubu, dark. An unknown name is refused and the theme is
  unchanged.
- There is **no** `wet.width()` / `wet.height()`; the applet's size lives on the `WetApp`, which the
  host owns.

The gaps that matter for slermes are therefore not in the language or the widget framework. They are
the three things neither repo supplies: a window, an input source and glyphs — which is exactly the
host layer this document already says has to be written either way.

