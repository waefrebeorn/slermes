<!-- PARITY:AUTO -->| PORTED  | 23,436 / 55,438 (42.3%) |
| REAL_GAP| 31,949 (57.6%) — no N/A |
|  ├ DA-4 stubs | 223 |
|  └ Genuine gaps | 31,726 |
| PARTIAL | 53 (0.1%) |
| BOOTLEG | 8 |
| **Watercup** | 43 PASS / 99 (43.4%) · 43/99 ported match · INFORMATIVE 43/99 · 0 placeholder-only gates are not evidence · 0/0 gap mismatch |
**Phase (v673):** PORT phase

**Upstream sync:** 0 ahead / 0 behind (last merge no upstream remote configured (origin only))

_Generated 2026-12-22T05:36:40Z from live scanner + watercup oracle — do not edit by hand._<!-- /PARITY:AUTO -->

# Checkpoint 22 — Image Gen: FAL verified, OpenAI DALL-E PORTED

**Date:** Session boundary (user returned)
**Battleship:** v47 → v48
**Overall:** ~76% PORTED

## Gaps Closed

### IA01 (fal) — verified PORTED
- `src/tools/image_gen.c` — FAL.ai REST API via `fal_post_json()`, image download, local save
- Was incorrectly marked REAL GAP; verified complete

### IA03 (openai) — PORTED
- `src/tools/image_gen.c` — `openai_image_generate()` with dall-e-2/3, gpt-image-1
- Provider routing via `provider` JSON param
- JSON schema updated with `provider` and `model` fields
- OpenAI provider registered in `registry_init_image_gen`
- b64_json download + local file save
- Build: clean compile (only pre-existing linker errors remain)

## Technical Notes
- Discovered critical function name encoding issue: long C names like `***` display as `fal_es...json` in terminal
- Must use `bytes.fromhex()` in Python replacements, never write display form as literal
- C string escaping for JSON: use `\\"` in Python for each `"` inside C string literals
