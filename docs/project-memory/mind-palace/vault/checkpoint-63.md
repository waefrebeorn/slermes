<!-- PARITY:AUTO -->| PORTED  | 21,544 / 50,359 (42.8%) |
| REAL_GAP| 28,773 (57.1%) — no N/A |
|  ├ DA-4 stubs | 212 |
|  └ Genuine gaps | 28,561 |
| PARTIAL | 42 (0.1%) |
| BOOTLEG | 8 |
| **Watercup** | 63 PASS / 157 (40.1%) · 63/157 ported match · INFORMATIVE 63/157 · 0 placeholder-only gates are not evidence · 0/0 gap mismatch |
**Phase (v673):** PORT phase

**Upstream sync:** 0 ahead / 0 behind (last merge unknown)

_Generated 2026-12-14T14:22:55Z from live scanner + watercup oracle — do not edit by hand._<!-- /PARITY:AUTO -->

# Checkpoint 63 — AG25 extract_reasoning ported (12/24)

## Analysis: Python `agent_/agent_runtime_helpers.py:extract_reasoning()` → C `extract_reasoning()`

### What
Extracts reasoning/thinking content from an assistant message. Checks the structured `reasoning` field first, then scans `content` for think/reasoning XML blocks (`<think>`, `<thinking>`, `<reasoning>`, `<thought>`, `<REASONING_SCRATCHPAD>`) using the same tag definitions and scanner already in `agent_message_sanitize.c`. Returns combined reasoning text or NULL.

### Evidence
- **Implementation:** `src/agent/agent_message_sanitize.c:849-958` — `extract_reasoning(content, reasoning)`
- **Header:** `include/hermes_agent.h:253-255`
- Python original: `agent/agent_runtime_helpers.py:990-1068` (82 lines)

### Impact
- **AG25:** 11/24→12/24 public functions ported (50%)
- **Name parity:** Matches Python `extract_reasoning()` exactly

### Build & Test
- **Build:** Clean compile, 0 errors (1 pre-existing warning: sanitize_structure_surrogates_json unused)
- **Tests:** 4/4 pass
- **Battleship:** v90
