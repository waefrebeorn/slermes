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

# Checkpoint 64 — AG25 anthropic_prompt_cache_policy ported (13/24)

## Analysis: Python `agent/agent_runtime_helpers.py:anthropic_prompt_cache_policy()` → C `anthropic_prompt_cache_policy()`

### What
Pure decision function that determines whether to apply Anthropic prompt caching and which layout to use (native Anthropic vs OpenAI-wire envelope). Takes provider, base_url, api_mode, model as strings and returns (should_cache, use_native_layout). Checks against known caching-capable providers: native Anthropic, OpenRouter Claude, Nous Portal, third-party Anthropic-compatible gateways, MiniMax, and Alibaba-family Qwen models.

### Evidence
- **Implementation:** `src/agent/prompt_caching.c:280-398` — `anthropic_prompt_cache_policy(provider, base_url, api_mode, model, &use_native_layout)`
- **Header:** `include/prompt_caching.h:129-146`
- Python original: `agent/agent_runtime_helpers.py:1153-1255` (106 lines)

### Impact
- **AG25:** 12/24→13/24 public functions ported (54%)
- **Name parity:** Matches Python `anthropic_prompt_cache_policy()` exactly

### Build & Test
- **Build:** Clean compile, 0 errors
- **Tests:** 4/4 pass
- **Battleship:** v91
