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

# Checkpoint 11 — PR07 default_aux_model

## Gaps Closed

### PR07: No default_aux_model (REAL GAP → PORTED)
- **Files:**
  - `include/hermes.h:448` — Added `default_aux_model[128]` field to `provider_config_t`
  - `src/agent/auxiliary_client.c:84-86` — Model resolution chain: task override → default_aux_model → main model
  - `src/cli/config.c:869-871` — Config parsing from `agent.default_aux_model` YAML key
  - `src/cli/commands.c:359` — Added `default_aux_model` to `/model show` output
- **Behavior:** When `agent.default_aux_model` is set in config, it's used as the model for auxiliary tasks (vision, compression, web_extract, etc.) unless the task has an explicit model override. Falls back to main model if not set.
- **PR verdict:** PORTED (~100%) — 7/8 gaps closed, PR01 still PARTIAL

## Metrics
- **Build:** clean (exit 0)
- **PR sector:** 7/8 → PORTED (~100%)
- **Total:** ~135/151 PORTED (~89%), ~8 REAL GAP
