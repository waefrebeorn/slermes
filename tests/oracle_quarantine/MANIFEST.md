# Quarantined oracles

An oracle lives here when its *reference* no longer exists in the quarry, so nothing it measures can be re-derived and no
C work can turn it green. These are not failures and not "in progress": they are outside the parity set.

The distinction that decides entry (see `docs/dev/reference-moved.md`, Classes A–D):

- **moved** — the file still exists somewhere under the quarry under a new path or basename. Fix `RENAMES` in
  `tests/quarry_paths.py` and the area comes back with no oracle edit. These stay in `tests/`.
- **removed** — the file is gone and its replacement is a separate repository or an absent plugin package. The oracle is
  quarantined here, so the census counts it as *quarantined* rather than as a red area that looks like port debt.

Quarantine, not deletion: the fixture and the oracle are the only record of what that path used to do, and the C module
still ships. Moving the file back into `tests/` — plus a `RENAMES` row if the reference ever lands in the quarry — restores
the gate unchanged.

Everything the area owned moves here together — `oracle_<area>.py`, `fixtures/<area>.jsonl` and, when it had one,
`expected/<area>.expected`. Leaving the recorded verdict behind in `.testbin/expected/` is what makes a removed reference
grade GREEN or RED forever: the scan finds a verdict nobody can re-derive. `tools/areas.c` scans this directory and badges
the area `QUARANTINED` before any other rule, so a stale `.expected` cannot outvote the quarantine.

| area | reference that was removed | upstream commit | date | where it went |
|---|---|---|---|---|
| `gemini_native_adapter` | `agent/gemini_native_adapter.py` | `5829608b49` | 2026-11-25 | bundled `plugins/model-providers/google/` package, not in this checkout |
| `w10_geminilong_ef98e5` | `agent/gemini_long_decode.py` | `5829608b49` | 2026-11-25 | same cutover as above |
| `gmeetjson` | `plugins/google_meet/_jsonfile.py` | `fdba7e748c` | 2026-11-28 | Google Meet moved to a separate Hermes Labs plugin repo |
| `w6_feishulark_1501ff` | `tools/feishu_lark.py` | `cad3ea20c7` | 2026-11-28 | Feishu/Lark moved to a separate Hermes Labs plugin repo |

`gemini_transport_flow` points at the same removed adaptor but is **not** quarantined here: it also drives
`agent/transports/*`, which still exist, so it is re-pointed rather than withdrawn.

## What keeps this honest

- The scan tooling counts a quarantined area separately from `RED`. A red area means "measured and diverging"; a
  quarantined area means "not measurable". Collapsing the two is how a repo ends up with a wall of red that nobody can
  attribute, and with green counts that move when files are merely moved around.
- Each row carries the removal commit *and* its commit date, taken from `git log --diff-filter=D -1 -- <path>`, so the
  claim is reproducible rather than remembered.
- The ported C for these paths is untouched. Withdrawing the gate withdraws a *claim*, not a feature; the modules are
  still exercised indirectly through the transport and provider areas whose references remain.
