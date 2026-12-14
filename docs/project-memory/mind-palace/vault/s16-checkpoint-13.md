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

# Checkpoint 13 — TD21/TD22 Reclassifications

**Changes:**
1. **TD21 N/A** — `tools/managed_tool_gateway.py`: Python-specific Nous gateway routing (OAuth token resolution, vendor gateway URL building). C uses direct API calls, no vendor gateway system.
2. **TD22 N/A** — `tools/neutts_synth.py`: Python TTS subprocess helper (calls `neutts` Python package). C has native TTS (`src/tools/tts.c`).

**Net gaps closed: 2 reclassifications**
