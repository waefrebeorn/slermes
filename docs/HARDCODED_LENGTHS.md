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

# Hand-counted byte lengths: sweep and remaining review

Rule: a length passed next to a string literal is **derived** (`sizeof "lit" - 1`, or
`sizeof "lit"` when a NUL is wanted), never typed. A typed count drifts the moment the literal changes,
and it fails silently — either an over-read past the NUL or a comparison that stops mid-phrase.

## What was fixed

| class | sites | change |
|---|---|---|
| `memcpy(dst, "lit", N)` | 55 | `sizeof "lit" - 1` (N == literal length) or `sizeof "lit"` (N == length + 1, the copy-the-NUL idiom) |
| compare with N > literal length (`strncmp`/`memcmp`) | 48 | `sizeof "lit" - 1` — the old N read past the terminator |
| compare with N == literal length − 1 | 24 | `sizeof "lit" - 1` — off-by-one that silently shortened the match |

Total: **127 sites across 75 files**. Verified by a full `make -j8 slermes` (RC 0, 33 MB binary).

## Still ambiguous — needs a human decision, deliberately NOT changed

27 sites compare a **prefix** shorter than the literal by 2+ characters. Some are intentional
(`"deepseek-v3"` matched as `"deepseek-v"`), some look like mistakes (`"op://"` compared for 4 chars
matches `op:/x`). Changing these changes behaviour, so they are listed rather than "fixed":

- `src/agent/credential_pool_custom.c` — `strncmp(raw, "op://", 4)`
- `src/agent/insights.c` — `strncmp(scan, "\"arguments\":\"", 12)`
- `src/agent/provider_profiles_builtin.c` — `"anthropic/"` 9, `"deepseek-v"` 9, `"deepseek-v3"` 10 (x2)
- `src/agent/context_compressor_pure.c` — `strncmp(p, "\"exit_code\"\\s*:\\s*0", 6)`
- `src/gateway/platforms/platforms_base_helpers.c`, `platforms_base_media.c` — `"[[as_document]]"` 14,
  `"[[audio_as_voice]]"` 17

Each needs the intent read from the surrounding code before either the count or the literal changes.

## Why this matters beyond tidiness

The same class produced a live bug in `fuzzy_match_find_closest_lines`: a hand-counted header length
(74) and hand-typed glyph widths (2 and 3) printed literal `\x` text when the first attempt got them
wrong. That path now uses `ds_put()` (strlen) with named `WS_DOT` / `WS_ARROW` / `WS_HDR` / `WS_SENT` /
`WS_TAIL` / `BLOCK_SEP` literals.
