"""twin for agent/error_classifier.py:_extract_message.

The port takes str(error) as a string; the twin builds an exception whose __str__ is exactly that,
so both sides see the same fallback text.
"""
import json as _json
from watercup_twin_runtime import TwinBase


class _Err(Exception):
    pass


class _Twin(TwinBase):
    PY_MODULE = "agent/error_classifier.py"
    PY_FN = "_extract_message"
    C_FN = "_extract_message"

    def call(self, inp, inputs, idx=0):
        obj = _json.loads(inp)
        return self._fn(_Err(obj.get("error", "")), obj.get("body") or {})

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
