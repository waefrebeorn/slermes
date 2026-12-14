"""twin for agent/background_review.py:_msg_text -- takes a message dict, so the fixture is JSON."""
import json as _j
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/background_review.py"
    PY_FN = "_msg_text"
    C_FN = "bg_review_msg_text"

    def call(self, inp, inputs, idx=0):
        return self._fn(_j.loads(inp))

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
