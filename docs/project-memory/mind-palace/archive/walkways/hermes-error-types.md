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

# Error Types — K01-K05

**Status: 5/5 (100%) — ✅ completed 2026-05-22**

- K01: ValueError — `hermes_error_t` with `HERMES_ERR_VALUE` type
- K02: TypeError — `HERMES_ERR_TYPE`
- K03: RuntimeError — `HERMES_ERR_RUNTIME`  
- K04: OSError — `HERMES_ERR_OS` with errno capture + strerror
- K05: TimeoutError — `HERMES_ERR_TIMEOUT`

**File:** `include/hermes_error.h`, `src/hermes_error.c`
**Tests:** `tests/test_hermes_error.c` — 11 tests
**API:** Macros `hermes_err_value()`, `hermes_err_type()`, `hermes_err_runtime()`, `hermes_err_os()`, `hermes_err_timeout()`, `hermes_errno()`. Thread-local `hermes_set_last_error()` / `hermes_get_last_error()`.
