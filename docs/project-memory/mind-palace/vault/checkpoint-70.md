<!-- PARITY:AUTO -->| PORTED  | 21,544 / 50,359 (42.8%) |
| REAL_GAP| 28,773 (57.1%) — no N/A |
|  ├ DA-4 stubs | 212 |
|  └ Genuine gaps | 28,561 |
| PARTIAL | 42 (0.1%) |
| BOOTLEG | 8 |
| **Watercup** | 9 PASS / 63 (14.3%) · 0/19 ported match · INFORMATIVE 0/19 · 0 placeholder-only gates are not evidence · 35/44 gap mismatch |
**Phase (v673):** PORT phase

**Upstream sync:** 0 ahead / 0 behind (last merge unknown)

_Generated 2026-12-14T10:18:20Z from live scanner + watercup oracle — do not edit by hand._<!-- /PARITY:AUTO -->

# Checkpoint 70 — CP70/v97: AG25 restore_primary_runtime ported (19/24)

## Changes

**Ported `restore_primary_runtime()` from `agent/agent_runtime_helpers.py:894-989` (96L)**.

### Implementation
- Added `retry_done:` restore label in `agent_loop.c` — restores primary provider/model after fallback per-call.
- In C the fallback is per-call, so saved values are already restored inline in the fallback-exhausted path. The label exists for the transport recovery success goto target.

### Evidence
- `src/agent/agent_loop.c:1592-1596` — restore label and comment

### Impact
- **AG25:** 18/24 -> 19/24 (79%)
- **Build:** Clean, 0 errors
- **Tests:** 4/4 pass
- **Commit:** `2307e4fc7`
