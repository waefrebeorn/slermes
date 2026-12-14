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

# Parity baseline audit

`tests/.parity_baseline.json` claims 17777 upstream features, generated 2026-09-07T07:07:37Z from commit `63279301bcbd`.
The LIVE reference the gates compare against is the working tree in `C:\Users\eman5\hermes-agent`,
which has been **refactored** since: large modules were split into focused siblings.

## Measured

| bucket | entries |
|---|---|
| symbol defined in the named module | 10001 |
| module exists, symbol lives elsewhere (moved) | 4675 |
| module exists, name appears but not as def/class | 1269 |
| baseline module does not exist at all | 1832 |

Method: for every `module:symbol` entry, open `module` under the quarry, collect `def`/`class`/module-level
assignment names, then classify. A random sample of six "missing" symbols was checked by a full-tree
`def`/`class` index: **five had moved** to a new sibling module (`gateway/run_startup.py`,
`hermes_cli/cli_info_mixin.py`, `tools/skills_hub_install.py`, `persistence/sqlite/_holder.py`,
`agent/account_usage_nous.py`) and one was genuinely absent. So the dominant defect is **stale paths**,
not deleted functionality.

## Why this matters

A gate built from a baseline entry points its twin at `py_module` + `py_fn`. When the symbol moved, the
twin imports a module that no longer defines it, so the gate reports a gap for a function that exists and
works -- and the "fix" is a re-point, not a port. This is the mechanism behind a large share of the
UNMEASURED bucket, and it is why several gates earlier in this project turned out to target names the
reference never had.

## Repoints

`docs/parity_repoints.tsv` holds every entry whose symbol resolves to **exactly one** module in the
current tree:

```
new_module:symbol	baseline_module:symbol
```

3200 entries are re-pointable this way. 873 are ambiguous (the name is defined in more than one
module -- resolve by package proximity, not by first hit) and 2434 have no definition anywhere in
non-test code, which is the real candidate list for deletion rather than porting.

Nothing is applied automatically: a re-point is a claim about identity, and two modules can define a
same-named helper with different semantics.
