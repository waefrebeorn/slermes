<!-- PARITY:AUTO -->| PORTED  | 21,544 / 50,359 (42.8%) |
| REAL_GAP| 28,773 (57.1%) — no N/A |
|  ├ DA-4 stubs | 212 |
|  └ Genuine gaps | 28,561 |
| PARTIAL | 42 (0.1%) |
| BOOTLEG | 8 |
| **Watercup** | 5,928 PASS / 8,909 (66.5%) · 1239/2354 ported match · INFORMATIVE 1234/1563 · 791 placeholder-only gates are not evidence · 971/5187 gap mismatch |
**Phase (v673):** PORT phase

**Upstream sync:** 0 ahead / 0 behind (last merge no upstream remote configured (origin only))

_Generated 2026-12-14T09:49:22Z from live scanner + watercup oracle — do not edit by hand._<!-- /PARITY:AUTO -->

# Checkpoint 17 — Battleship Reclassification Round 2

## TD Sector → FULLY PORTED
All 8 TD gaps verified as already implemented in C code.

## Provider Fields (PR04-PR07) → PORTED
Added env_vars, auth_type, display_name, signup_url, default_aux_model to provider_t.

## AL09 → PORTED
Truncated response continuation implemented.

## GW16 → PARTIAL
`src/api_server.c` (1232 lines) covers core endpoints. Missing: /v1/responses, /v1/runs, session messages/fork.

## Summary of All Sectors

| Sector | Status | REAL GAP |
|--------|--------|----------|
| AL | PARTIAL | AL07 |
| CL | PORTED | 4 small |
| GW | PORTED | 15 (mostly cosmetic) |
| TD | PORTED | 0 |
| PR | PORTED | 8 (PR01/PR08/PR09 are XL) |
| CR | PORTED | 9 |
| SK | PORTED | 3 |
| ME | PORTED | 2 |
| SE | PORTED | 9 |
| RD | PORTED | 0 |
| MS | AUDITED | ~5 (down from 21) |
| PL | AUDITED | 2 (PL14, PL18) |
| TU | AUDITED | 3 |
| AC | AUDITED | 4 |
