"""twin for agent/moa_loop.py::_reference_messages.

OBSERVABLE = json.dumps of the rendered list, which is what the harness renders from the C json_dumps_default.
The old twin folded the int return of a function that printf'd its own docstring.
"""
import json as _json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/moa_loop.py"
    PY_FN = "_reference_messages"
    C_FN = "moa_u_reference_messages"

    def call(self, inp, inputs, idx=0):
        try:
            msgs = _json.loads(inp) if isinstance(inp, str) else inp
        except Exception:
            msgs = []
        return _json.dumps(self._fn(msgs if isinstance(msgs, list) else []))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else "[]")


_t = _Twin()
trace = _t.trace
run = _t.run
