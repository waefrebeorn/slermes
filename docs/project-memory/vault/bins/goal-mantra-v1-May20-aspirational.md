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

# Goal Mantra — Hermes C Translation (Archived v1, May 20)
**⚠️ OUTDATED — Replaced by goal-mantra.md (May 25 HONEST)**

**Translate Hermes Agent Python → C, zero-dependency single binary.**

Phase 1: Foundation deps (JSON/YAML/HTTP/crypto/DB/display → C wrappers)
Phase 2: Agent core (loop + LLM client + CLI → C)
Phase 3: Tools (file/terminal/web/skills → C)
Phase 4: Gateway (server + platform adapters → C)
Phase 5: Advanced (cron/skills/edge → C)

**Rules:**
- No Python runtime dependency
- Single compiled binary
- Track alongside Python in same repo (C/ dir)
- Every pull: digest → implement → build → commit
- No time goals. Loop until done.
