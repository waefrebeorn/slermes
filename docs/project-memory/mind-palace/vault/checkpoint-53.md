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

# Checkpoint 53 — AG25 extract_rate_limit_reset ported

**Battleship:** v79→v80

## What was done

### AG25: extract_api_error_context → extract_rate_limit_reset

- New function `extract_rate_limit_reset()` added to `src/agent/llm_client.c:1543-1624`
- Port of Python `agent/agent_runtime_helpers.py:extract_api_error_context()`
- Extracts rate-limit reset timing from HTTP response headers:
  - `Retry-After` header (RFC 7231) — seconds or HTTP-date, parsed via `http_parse_retry_after()`
  - `X-RateLimit-Reset` header — Unix timestamp or seconds-from-now
- Falls back to JSON body fields: `retry_after` (seconds from now), `reset_at` / `resets_at` (Unix timestamps)
- Wired into `credential_pool_report()` call at `llm_client.c:1037` — replaces hardcoded `0` with actual extracted value
- Previously credential_pool_report defaulted to 60s delay on 429s; now respects actual server timing

### Build/Test
- Clean compile, 0 errors
- 4/4 tests passing

### Classification Changes
- AG25 agent_runtime_helpers: 5/24 → 6/24 functions ported (21% → 25%)