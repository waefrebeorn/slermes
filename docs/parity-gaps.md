# hermes -> slermes parity gap inventory

Generated from the recovered (py_module, py_fn, c_fn) mapping + current gate state.

- **C-exists (verify): 8,240** — a C impl already exists; run gates, no new code needed. **Biggest lever.**
- **needs-port: 11,523** — Python fn has no C impl yet; must be written.
- **dead: 1,384** — target module absent in the quarry (excluded).

## Priority order (biggest parity gain first = C-exists by area)
1. hermes_cli  — 2,913 C-exists, 4,586 needs-port
2. agent       — 2,218 C-exists, 2,295 needs-port
3. gateway     — 1,307 C-exists, 1,507 needs-port
4. tools       —   991 C-exists, 1,527 needs-port
5. cron / terminal_backends / persistence / speech / plugins / approval / ... (smaller)

## Work method
- **C-exists** -> fast-lane: regenerate a CORRECT gate (links the real symbol, value twin,
  adaptive discriminating fixtures), run, relabel verified -> PORTED. ~10-15% match per pass.
- **needs-port** -> write the C fn (Agentastic swarm slices `/mnt/c/.../tests/watercup/build/_ap_<area>.json`,
  output `src/<area>/agentastic_ports_<area>.c`), then gate it.
- Uniform swarm contracts need wrapper adaptation to real signatures before product use.

See tests/watercup/gen.py (generator) and _fastlane.py (batch driver; runs generation in a throwaway CWD).
