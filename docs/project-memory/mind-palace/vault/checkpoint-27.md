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

# Checkpoint 27 — EN08 Docker file_sync, EN08 now fully wired

## Gaps closed

### EN08 (file_sync) — PARTIAL → more complete
- `src/tools/terminal.c:434-446` — Added ~/.hermes volume mount to Docker backend
- Docker backend now mounts host's ~/.hermes into container at the same path (read-only)
- Combined with checkpoint 25's SSH scp-based upload, file_sync is now wired for both SSH and Docker backends
- Still missing: Modal backend (requires Modal SDK), sync-back on cleanup

## Build
- Clean compile, 0 errors
- 4/4 tests pass
