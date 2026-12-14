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

# Checkpoint 66 — AG25 copy_reasoning_content_for_api ported (15/24)

## Analysis: Python `agent/agent_runtime_helpers.py:copy_reasoning_content_for_api()` (71L) → C `copy_reasoning_content_for_api()`

### What
Copies provider-facing reasoning fields from stored messages onto API replay messages. Handles 5 edge cases:
1. Explicit reasoning_content → preserve verbatim (empty→" " upgrade for pad providers)
2. Cross-provider poisoned history → inject " " on tool-call turns with reasoning
3. Promote internal 'reasoning' field to 'reasoning_content'
4. DeepSeek/Kimi/MiMo thinking mode → inject " " on all assistant messages
5. No reasoning content → leave API message unchanged

### Evidence
- **Implementation:** `src/agent/llm_client.c:2025-2086` — `copy_reasoning_content_for_api()`
- **Header:** `include/hermes_agent.h:273-278`
- Python original: `agent/agent_runtime_helpers.py:1987-2055` (71 lines)

### Impact
- **AG25:** 14/24→15/24 public functions ported (62%)
- **Name parity:** Matches Python `copy_reasoning_content_for_api()` exactly

### Build & Test
- **Build:** Clean compile, 0 errors
- **Tests:** 4/4 pass
- **Battleship:** v93
