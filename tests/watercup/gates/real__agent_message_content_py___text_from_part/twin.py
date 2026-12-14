"""twin for session_rules/turns.py:_text_from_part."""
import json as _j
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "session_rules/turns.py"
    PY_FN = "_text_from_part"
    C_FN = "st_text_from_part_json"

    def call(self, inp, inputs, idx=0):
        return self._fn(_j.loads(inp))

    def norm(self, c, result):
        c.valstr(_j.dumps(result))


_t = _Twin()
trace = _t.trace
run = _t.run
