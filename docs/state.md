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

# Slermes — Project State

The sentinel above is the live scanner verdict, owned by `make parity`.
This file keeps no hand-typed parity counts — they go stale the moment they
are written. For the ranked work list see
[WORK_DASHBOARD.md](WORK_DASHBOARD.md); for the honest numbers' method see
[parity-summary.md](parity-summary.md) and [PARITY_LEDGER](../PARITY_LEDGER.md).

## What is true structurally

- **One native C11 binary** (`slermes` / `slermes.exe`), zero Python at
  runtime. Entry point `src/main.c` dispatches CLI / gateway / cron / acp /
  mcp-serve / api-server.
- **Main-only port** → `origin main` (no feature branches; stale tips under `archive/*`). Python quarry:
  `C:/Users/eman5/hermes-agent` (upstream `NousResearch/hermes-agent`). C
  work is never pushed back upstream.
- **Whole-ecosystem mission** — agent, tools, platforms, plugins, and every
  third-party dependency gets SLERMed from scratch in C11. No N/A, nothing
  "not doable".
- **Verification stack** — battleground scanner (static) → differential
  oracle (behavioral) → watercup trace-cups (path parity) → build health +
  port-object gates. A port is parity-closed only when oracle AND watercup
  say MATCH.

## Re-establish live state (discover, don't synthesize)

```bash
cd C:/Users/eman5/slermes
git branch --show-current && git log --oneline -3 && git status --short
make parity                                   # scan + watercup + walkway
python tests/verify_build_health.py --no-link # MSYS2 env child
bash tests/run_all_oracles.sh                 # ORACLE_JOBS=1 on MSYS2
bash tests/run_slv_tests.sh
python tests/parity_reality.py                # body-level reality
python scripts/gen_port_stages.py             # module funnel S0-S6
```

Dev-box environment facts (Smart App Control, winlibs toolchain, retry
doctrine): [POST_REBOOT_RESUME.md](../POST_REBOOT_RESUME.md).

## History

Session-by-session history through the latest rewrite is archived in
[archive/state-history-pre-the latest run.md](archive/state-history-pre-the latest run.md)
and `docs/project-memory/museum/`. Those are historical notes, not current state — never
quote their counts as live.
