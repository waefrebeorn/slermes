"""twin for session_rules/turns.py:_msg_has_payload. The fixture is the message dict itself."""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "session_rules/turns.py"
    PY_FN = "_msg_has_payload"

    def call(self, inp, inputs, idx=0):
        return self._fn(json.loads(inp))

    def norm(self, c, result):
        c.valstr("1" if result else "0")


_t = _Twin()
trace = _t.trace
run = _t.run
