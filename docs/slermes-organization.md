<!-- PARITY:AUTO -->
| PORTED  | 21,544 / 50,359 (42.8%) |
| REAL_GAP| 28,773 (57.1%) — no N/A |
|  ├ DA-4 stubs | 212 |
|  └ Genuine gaps | 28,561 |
| PARTIAL | 42 (0.1%) |
| BOOTLEG | 8 |
| **Watercup** | 5,928 PASS / 8,909 (66.5%) · 1239/2354 ported match · INFORMATIVE 1234/1563 · 791 placeholder-only gates are not evidence · 971/5187 gap mismatch |
**Phase (v673):** PORT phase

**Upstream sync:** 0 ahead / 0 behind (last merge no upstream remote configured (origin only))

_Generated 2026-12-14T09:49:22Z from live scanner + watercup oracle — do not edit by hand._
<!-- /PARITY:AUTO -->

# Slermes organization — slermes is slermes

Standing rules for this tree. When a change and this document disagree,
this document wins until it is edited in the same commit.

## 1. Identity: Slermes is Slermes

- Slermes-owned code says **slermes**, never hermes. That covers source
  identifiers, header and directory names, build macros, env vars,
  on-disk config/state paths (`.slermes`, not `.hermes`), user-facing
  strings, and documentation about Slermes itself.
- The one legitimate place the reference name appears is **parity
  provenance**: a gate's `py_module`/`py_fn`, a twin importing the live
  Python tree, and `PoP:` annotations joining a C function to the Python
  function it ports. That names the thing being measured, not Slermes.
- Single source of identity: `include/slermes_identity.h`
  (`SLERMES_NAME`, `SLERMES_DISPLAY_NAME`, `SLERMES_VERSION`,
  `SLERMES_RELEASE_DATE`, version parts). The build may override the
  version macros with `-D`; nothing else may hardcode a version string.
- `HERMES_VERSION` / `HERMES_RELEASE_DATE` are gone from owned code
  (build, runner, C sources, headers — measured 2026-12-07, zero hits
  outside the vendored reference tree and gate provenance).

### Burn-down order for the remaining hermes names in owned C

Measured starting census (owned C under src/, include/, lib/, tools/,
excluding build output, dated 2026-12-07):

- identifiers `hermes_*`: ~32k hits in ~5.4k files
- string literals containing hermes: ~12k hits in ~4.7k files
  (includes `#include "hermes_*.h"` lines — the header names themselves)
- `HERMES_*` macros: ~4.2k hits in ~1.1k files
- files/dirs named `hermes*`: ~1.3k files

Convert in this order, one measured bite at a time, never a blind
tree-wide replace:

1. **Identity/config surface first** — home dir, env-var prefixes,
   config keys, log/metric tags. Centralize behind one accessor
   (revolver pattern: env override, clamped, warned). A legacy
   `HERMES_HOME` read fallback may live in that one accessor only;
   it is deleted when the accessor is the last reader.
2. **Header/file names** — rename `hermes_X.h` to `slermes_X.h` with a
   one-line forwarding header left behind; delete the forwarder per
   directory once its includers are converted (measured by grep +
   object builds + gates).
3. **Identifiers** — `hermes_foo` → `slermes_foo` per subsystem, keeping
   a macro alias in the subsystem header during the transition so
   unconverted callers still link. PoP annotations and gate `c_fn`
   values move in the same bite.
4. **Directory names** — `src/hermes_cli/` mirrors the Python package
   name for provenance; rename only together with the parity scanner
   mapping, measured by a full oracle run.

## 2. No hardcoding

Hardcoded values are how one box's layout becomes everyone's bug.
Rules:

- **No absolute box paths** in owned code, build files, scripts or test
  infra: no usernames, no `C:/...` toolchain roots, no repo names of
  dead checkouts. Probe candidates, or take the path from the
  environment (`WATERCUP_PYTHON`, `MSYS_BASH`, `WATERCUP_QUARRY`,
  `SLERMES_HOME`).
- **No version/name strings outside `slermes_identity.h`** and the
  build pins in `build/config.mk` (`SLERMES_VERSION ?=` /
  `SLERMES_RELEASE_DATE ?=`). The build must not shell out to the
  reference tree to ask its name.
- **Numeric limits are revolvers**: a limit that can be wrong gets an
  env override with a safe default and ceiling, refuses non-decimal
  input, and warns when it clamps. Array extents stay compile-time;
  bounds checks use the runtime value.
- Reference-tree location is already resolved without hardcoding:
  `tests/watercup/watercup_paths.py` (env, config file, git config
  `slermes.quarry`, sibling scan). New infra copies that pattern.

## 3. Layout

- Ports: `src/` (by Python package area), headers `include/`,
  libraries `lib/`. Tools: C11 under `tools/` only (see AGENTS.md —
  no new Python tooling; twins under `tests/watercup/` are the
  reference under test, not tools).
- The live Python reference is the sibling quarry checkout
  (`../hermes-agent` by default, resolved per above), **not** the
  Python tree vendored at this repo's root. Organizing that vendored
  copy out is pending a measured bite: first prove nothing in the
  build/gates/oracles reads the in-repo copies, then move it under
  `reference/` (or delete it if the quarry is authoritative) in one
  commit with a full gate/oracle re-run.
- Root clutter (scratch dirs, stray binaries, dumps) is removed in
  measured bites: `git status` clean + build + one gate batch before
  and after. Nothing is deleted on suspicion.

## 4. Gate work tiers (standing order)

Work in this order; never jump a tier while an earlier one is unworked
in the area at hand:

1. **UNMEASURED** — run the gate, read the verdict, fix only measured
   defects, reclassify by evidence.
2. **DEAD_PATH** — verify deadness (grep the module incl. classes for
   the def; grep `src/` for C callers) before believing the label.
3. **DUPLICATE** — `superseded_by` keeper: PORTED wins, then `real__`,
   then shortest name. Batch classification writes must skip
   `superseded_by` gates.
4. **STUB_GATE** — harness never calls the real port. Grep the
   behaviour across `src/` first; rewire or write the port, then measure.
5. **GAP** — REAL_GAP / NON_DISCRIMINATING last: write the missing
   port with discriminating fixtures.

Report runner verdicts, never label totals, as progress.

## 5. Bites already landed under these rules

- `tool_guardrails` module closed (batches 1–3, 23 gates MATCH).
- Version identity: `include/slermes_identity.h` is the single source;
  `build/config.mk` no longer shells out to python3 in the quarry for
  the version; `tests/watercup/wc_run.py` defines `SLERMES_*`;
  all 34 C files that used `HERMES_VERSION`/`HERMES_RELEASE_DATE`
  converted and recompiled.
- `tools/fast.sh`: repo-relative python and `winlibs-env.sh` (was a
  dead `slermes/` checkout path), MSYS bash probed via `MSYS_BASH`,
  `cmd_clean` walks `$BUILD` instead of a corpse repo, `cmd_build`
  derives `USERPROFILE` from `$HOME`.
- Identity accessor flip + box-path purge (2026-12-08): the shared
  `hermes_home_dir` (`src/util_str.c`) now resolves `SLERMES_HOME`,
  then legacy `HERMES_HOME` (fallback only here), then `HOME/.slermes`
  — proven by a scratch driver over all three env combinations, with
  the four probe gates (`gateway_profile_arg`,
  `models_cache_entry_valid`, `list_quick_snapshots`, curator
  `is_enabled`) byte-identical in verdict before/after. The divergent
  static copies in `curator.c` (x2), `curator_backup_ports.c` and
  `media_cache.c` gained the missing `SLERMES_HOME` check (legacy
  order kept: they are PoP ports mirroring the reference until their
  gates are re-measured). Hardcoded `C:/Users/eman5` removed from
  `build/winlibs-env.sh` (probe: env, then cygpath of HOME, then
  `/c/Users/$USER`), `build/config.mk`, `build/test.mk` (`PY`:
  `WATERCUP_PYTHON`, sibling venv probe), `tools/{grade,wc_nondet,
  pop_targets,claims}.c` (`WATERCUP_PYTHON`/`WATERCUP_QUARRY`, sibling
  probes), and `build/plugins.mk` now installs to `~/.slermes/`.
  Fresh census (wc_census, 2026-12-08): 22,456 gates — 8,718 sentinel
  (STUB_GATE), 13,737 wired, 2,930 unknown-symbol.
- Fake-echo harness purge (2026-12-08): 3,264 gate harnesses share
  one generated template — parse the fixture, echo its `expected`
  field as the `cup`, call no port (sole extern is boilerplate).
  Sampled gates MATCH under wc_fast by construction (the fixture
  author's recorded answer compared to live Python; the C port is
  never exercised). 3,255 of them were labelled PORTED. All 3,260
  pure-template PORTED/UNMEASURED gates reclassified STUB_GATE with
  the fingerprint in `relabel_note` (3 not-pure + 1 DUPLICATE
  skipped, named in the commit). Rewiring a gate to its port and
  measuring a discriminating verdict is what restores PORTED —
  see should_probe_ollama_vision / inchannel_seed_allowed /
  target_mirror_eligible / the conversation-compression pair.
- Identity + hardcoding pass (2026-12-10): the shared probe is
  `scripts/_quarry.py` (`$SLERMES_QUARRY` → legacy `$HERMES_QUARRY` →
  sibling `../hermes-agent`; python via `$WATERCUP_PYTHON` → quarry
  venv → interpreter). All `C:/Users/eman5` box literals removed from
  `scripts/*.py` (37 files), `scripts/{check,land_wave,sync-upstream}.sh`
  and `scripts/rebaseline.sh` (probes instead). Tracked `__pycache__`
  untracked; upstream installer copies (`install.{sh,cmd,ps1}`,
  `hermes-gateway`) removed — slermes does not ship Hermes installers;
  stray upstream Python copies removed from `tools/` (C tools only).
  Mirrored reference strings (wire keys, `X-Title`, markers) stay until
  the reference renames them or the gate re-measures: identity-owned
  surfaces say slermes, parity literals say what the reference says.
- Quarry rebase to v1.0.0 (2026-12-10): `~/hermes-agent` checked out at
  tag `v1.0.0` (`2e0157dd93`, The Olympus Release, 2026-12-08) via
  `scripts/sync-upstream.sh` fetch. Re-baseline order per §4 skill
  reference: bake (`bake_all_oracles.py --write`, serial, lock-held) →
  record clean rows only → sweep; reds go to the known-reds registry,
  never recorded green. Tier work (UNMEASURED → DEAD_PATH → DUPLICATE →
  STUB_GATE → GAP) proceeds against the frozen v1.0.0 tree; DEAD_PATH
  labels are verified by import + PoP provenance + a measured verdict
  before they are believed, and `superseded_by` gates are skipped until
  the DUPLICATE tier.
- Full-tree reorganization (2026-12-10, user-ordered): measured clone
  census (46,820 functions; 1,565 identical-body groups) found the copy
  disease was generated per-file helpers, not whole files (zero
  identical-content files; 22 duplicate archive symbols).
  - `quarantine/` graveyard deleted (248 superseded port copies, zero
    build/gate references proven by grep before removal) + root junk.
  - Canonical helper TU `lib/libjson/slermes_py_helpers.c` +
    `include/slermes_py_helpers.h` is now the single owner for the
    truthiness/strdup/raise-spec/xsf/xfmt/number/hexval/typename
    families: 1,281 cloned bodies in ~900 files replaced by wrappers
    (per-variant semantics verified, raw-literal identity checked,
    C11 va_list cores for the variadic pair). Per-file names keep
    their signatures; gates measure through the wrappers.
  - Root vendored Python copies removed (97 files): gates proven
    byte-identical without them (46-MATCH sample), the three scripts
    that imported them repointed to the quarry via `_quarry.py`
    (`build_skills_index` imports fixed for the v1.0.0 skills_hub
    submodule split). The quarry is the only Python reference.
  - `.hermes/` project memory moved to `docs/project-memory/`
    (193 files; `~/.hermes` home-path refs in code/docs untouched —
    that surface is the §1 identity burn-down, a separate bite).
  - DUPLICATE tier graph repaired: 38 `superseded_by` cycles broken,
    3 missing terminals resolved, 18 NONDISCRIMINATING keepers
    reclassified on measured verdicts; duplicate archive symbols
    renamed in secondary TUs (keeper = gate-measured def).
  - Residual clone families (xfmt already landed; wordchar subgroups,
    falsy/chain_has getters, `lib/` copies) and the remaining
    duplicate symbols stay queued — census first, one family at a
    time, gates before/after.

## 6. Post-parity improvements (harvest list — parity first)

Slermes is a 1:1 parity port first: every Hermes behaviour exists here,
measured. Improvements land **after** the surface they improve is at
parity, are additive/gated, and must keep the parity gates green.
Candidates harvested 2026-12-07 from Crunch Code v0.2.0 by balaena01
(X post 2026-12-07; repo `github.com/balaena01/crunch-code`, MIT) —
a game-like harness whose GameMaster is a semi-autonomous orchestrator
agent over coding sessions:

- **Orchestrator session (GameMaster pattern)**: a standing agent
  session that creates sessions, assigns tasks, watches them, reads
  their reports, and wakes itself when a session ends, fails, or
  waits. Slermes equivalent: gateway + delegation + background
  processes exist; the improvement is the persistent orchestrator
  role with wake-on-child-event.
- **Approval deferral**: permission-needing operations become pending
  cards (24h) while other work continues; the operation executes when
  the user answers. Maps to Hermes approvals/clarify, made async and
  non-blocking for the rest of the turn.
- **Self timers**: the agent schedules its own wake-ups ("check CI in
  20 minutes") instead of busy-waiting. Maps to cron/scheduled runs.
- **Daily report + report frequency**: a 3–5 line daily digest (done /
  waiting / TODO), user-selectable quiet/normal/all reporting, and
  phone notification only when an answer is actually needed, with
  quiet hours.
- **Report verification**: cross-check the agent's reports against
  real session results and `git`, and surface discrepancies on
  screen. Same rule as this tree's measured-verdicts doctrine,
  applied to user-facing reports.
- **Useful/noisy feedback**: per-report useful/noisy marking, with a
  weekly digest proposing to cut the noisy categories.
- **Daily memory summary job**: the agent reorganizes its own notes
  on a schedule.
- **Persistent user rules file**: "from now on, always…" statements
  are written by the agent to a standing instructions file honored
  every session.
- **Model/agent handoff**: switching the underlying agent/model
  mid-conversation (e.g. Claude Code → Codex) carries the
  conversation over; reasoning-depth choice persists in the model
  menu.
- **Agents as models over a private endpoint**: autonomous agents
  callable as models through a tailnet-only server, one fixed
  session per agent, agent-made files browsable in the log.
- **Swarm limits + purpose check**: explicit time/task caps,
  a final leader check that the written purpose checklist was met,
  and resume-after-restart from the log.
