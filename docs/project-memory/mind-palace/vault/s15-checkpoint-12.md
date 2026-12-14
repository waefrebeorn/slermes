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

# Checkpoint 12 — Gateway Clarify + Reclassifications

**Changes:**
1. **TD19 CLOSED** — clarify_gateway: Added gateway-mode clarify with blocking wait, condvar, and session-scoped response matching. `src/tools/clarify.c` rewritten with dual CLI/gateway paths. `src/gateway/server.c` added `g_gw_clarify` state struct, `gw_clarify_begin/match/check_response/wire_response`. Wired into message processing path and init. `include/hermes.h` declarations added.
2. **MS82 N/A** — `agent/compression.py`: File does not exist in Python codebase. Battleship listed it erroneously.
3. **MS83 N/A** — `agent/caching.py`: File does not exist in Python codebase. Battleship listed it erroneously.
4. **TD20 N/A** — `tools/env_probe.py`: Python-specific environment probing tool (Python/pip/venv detection). C has no equivalent need — no Python runtime to probe.
5. **TD23 N/A** — `tools/openrouter_client.py`: 33-line Python convenience wrapper providing shared async OpenRouter client. C has native OpenRouter provider (`provider_openrouter.c`).

**Net gaps closed: 5 (1 implementation + 4 reclassifications)**
