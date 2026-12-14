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

# The 364 reds, classified

`tools/grade.c` runs each red area's harness, pipes its stdout into that area's oracle the same way the baker does, and
records the verdict. Measured 2026-11-30 against the re-baked fixtures.

    red areas                                     364
      no verdict  (oracle produced nothing)       186   <- measurement defect
      with verdict (a real difference)            178   <- 2,011 mismatched cases

## The two halves mean different things

**186 areas, no verdict.** The oracle ran and printed no `ORACLE <area>: N cases, M mismatches` line. Something in that
protocol is broken -- import, sandbox env, or crash -- and until it is fixed those areas cannot be graded at all. They are
not evidence that the port is wrong, and they are not evidence that it is right.

**178 areas, real differences.** Worst first:

    153  left_core_migration
     52  gw_service_lifecycle
     50  w21_methodstoo_16216e
     39  vision_analysis_flow
     38  commands_flow3          (F6: oracle NameError; the port defect behind it is fixed)
     36  google_chat_adapter_flow2
     30  tui_methods_plugins_flow
     29  browser_tools_flow

## A caveat about classifying the cause from the transcript

A first pass labelled 88 of these `RAISE` by looking for `__raise__` anywhere in the oracle transcript. That is wrong:
`__raise__` is a legitimate recorded ANSWER -- `{"__raise__": "AttributeError", ...}` is what the reference did for that
case, and the port is expected to match it. So "the reference raised" is a real divergence to match, not proof of an oracle
crash. The only reliable crash signal is the absence of the verdict line.

## What this changes

"364 red" was being treated as a worklist of port defects. It is 178 real divergences plus 186 broken measurements, and the
broken half has to be fixed before any of those numbers can be trusted.

Fix order:
1. the 186 no-verdict areas (measurement), because every other number depends on them;
2. then the 178, largest first, with `tools/grade.exe --only <area>` to reproduce any single one.

## The 186 no-verdict areas, diagnosed

`tools/grade.c` now keeps the oracle's stderr, so each one reports its exception:

| cause | areas |
| --- | --- |
| `FileNotFoundError` -- the oracle's `SRC` file does not exist | 121 |
| `ImportError` | 32 |
| `ModuleNotFoundError` | 6 |
| `FATAL missing live defs: [...]` -- oracle hunts symbols upstream renamed | 6 |
| `NameError` / `AttributeError` / `RuntimeError` | 5 |
| other | 16 |

Of the 121 `FileNotFoundError`:

- **85 name a Python file that no longer exists anywhere in the quarry.** Upstream deleted the module. Example:
  `tools/browser_launcher.py`.
- **30 are ambiguous** -- several upstream files share the basename, so no safe rewrite exists.
- **6 have a single basename match -- and it is wrong.** `plugins/platforms/qqbot/register.py` resolves to
  `plugins/platforms/signal/register.py`, a different platform's file. Basename matching is not a repair.

## What the 85 mean

An area whose reference was deleted upstream is not a failing gate. It is a gate on code that no longer has a counterpart:
either the port is now legacy that should be retired, or the behaviour moved into another module and the port should follow
it. Neither is a defect in the C, and neither can be decided mechanically.

That is the honest verdict for those areas, and it is not "red".

## Corrected totals

    364 red
     186 no verdict   -> 121 missing reference file (85 deleted upstream), 32 ImportError, 6 ModuleNotFound, 27 other
     178 real divergences  (2,011 mismatched cases)
      90 of those where the reference returned a value rather than raising

The worklist that can be acted on is the 178. The 186 need decisions about the reference, not edits to the port.

## The 178 with verdicts: what the reference actually said

Reading the mismatch blocks rather than the counts. Three samples, three different failure shapes, all on the PYTHON side:

    vision_analysis_flow   PY.ret = {"__raise__": "ModuleNotFoundError", "message": "No module named 'utils.url_safety'"}
                           C.ret  = true
    gateway_migrate_flow2  PY     = ImportError: cannot import name 'SHARED_LISTENER_MIRROR_PLATFORMS'
                                    from 'gateway.config' (unknown location)
    web_git_flow           PY.ret = {"__raise__": "NameError", "name '_git_argv0_unusable' is not defined"}
                           C.ret  = {"ok": true}

`(unknown location)` is the tell for a namespace package: **this repo has a `gateway/` directory**, and an oracle running with
cwd=slermes can resolve `gateway` to our C source tree instead of the reference.

### That hypothesis was tested and is wrong

    cwd=slermes (current)    -> ORACLE vision_analysis_flow: 178 cases, 39 mismatches
    cwd=quarry  (proposed)   -> ORACLE vision_analysis_flow: 178 cases, 39 mismatches

Identical. So cwd is not the cause of this one, and the `gateway` shadowing theory does not explain the class. Recorded
because a plausible mechanism that has been tested and rejected is worth more than one that has not been tested.

### What is established

The reference **raises** in the grading environment for these areas, and the C returns a value. Whether that raise is the
intended contract (the port should raise too) or an artefact of the sandbox (the port is right) is a per-area judgement that
this measurement cannot make. Until each is read, "178 real divergences" means "178 areas where the reference raised or
returned something different", not "178 port defects".

One area is already decided: `left_core_migration`, 153 of 153 mismatches, every one
`module 'hermes_cli.left_core_migration' has no attribute '_toolset_listed'` -- the oracle probes a symbol upstream renamed.
