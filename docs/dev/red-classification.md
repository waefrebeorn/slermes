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
