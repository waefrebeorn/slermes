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

# Next Session Prompt — copy-paste ready

```
Goal: Close function-level parity gaps (REAL_GAP) across ALL Python modules
and SLERM the third-party dependencies. Rewriting from scratch in C is the
point; there is NO N/A and nothing "not doable".

Form-not-function gap: any C function whose body is (a) a hardcoded return
default with an excuse comment, (b) printf+return-0 echo, or (c) a PoP
annotation with an empty/stub body — is a REAL_GAP. Close it with real logic.

Live counts: run `make parity` and read the sentinel. Do NOT trust any
hand-typed number in this prompt — the sentinel is the only live truth.

System:
- make parity        -> scan + watercup + walkway (refresh all sentinels)
- bash tests/run_all_oracles.sh   -> differential oracle gate (ORACLE_JOBS=1)
- bash tests/run_slv_tests.sh     -> slerm-Lua suites
- python tests/verify_build_health.py --no-link  -> build + port-object gate
- python tests/parity_reality.py  -> body-level honest scoreboard

Priority:
1. Close pure-function REAL_GAPs (oracle + watercup proof per bite).
2. Expand watercup coverage; fix ported-gate harness signatures.
3. SLERM the dependency front (c11_whisper, SQLite engine, ncurses->Lua).
4. Sync upstream when the sentinel's behind-count is non-zero.

Loop: scanner detail -> grep src/include/lib before writing -> implement or
alias -> oracle + watercup -> build -> commit to integrate. One module at a
time; never stop between gaps. Behavior first, annotations last.
```
