"""twin for agent/context_compressor.py:_build_anchor_index.

The fixture carries the turn list as JSON, exactly as the C side parses it. `norm` cups the returned text
unchanged: Python returns "" when it finds no sections and the port strdup("")s the same, so the two align
without a None/"" special case.
"""
import json
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "_build_anchor_index"
    C_FN = "cc_build_anchor_index"

    def call(self, inp, args, idx):
        return self._fn(json.loads(inp))

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
