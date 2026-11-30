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
