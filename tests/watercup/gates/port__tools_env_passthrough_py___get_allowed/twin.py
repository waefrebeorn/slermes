"""twin for tools/env_passthrough.py:_get_allowed.

The generated scaffold expected a tuple with an int out-parameter ("out_count"), but the reference returns a
set[str] -- the process-wide skill passthrough allowlist. Rendering len() of a set as an int compared a
count against a list of names, so the gate could only ever report constant divergence.
"""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "terminal_backends/env_passthrough.py"
    PY_FN = "_get_allowed"
    C_FN = "envp_get_allowed"

    def norm(self, c, result):
        # A set has no stable iteration order; sort so the cup is deterministic.
        if isinstance(result, (set, frozenset)):
            c.valstr("\n".join(sorted(str(x) for x in result)))
        elif isinstance(result, (list, tuple)):
            c.valstr("\n".join(sorted(str(x) for x in result)))
        else:
            c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
