"""twin for tools/clarify_gateway.py::has_pending -- moved to approval/clarify_gateway.py.

The old twin looked up sys.modules['tools.clarify_gateway'] (the module no longer defines has_pending)
and got None/AttributeError on every input (GATE DEFECT, one flat cup). It now uses the live module and
swaps its module-level _entries/_session_index dicts with the fixture's.
"""
import json as _json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "approval/clarify_gateway.py"
    PY_FN = "has_pending"
    C_FN = "cg41_has_pending_json"

    def call(self, inp, inputs, idx=0):
        fx = _json.loads(inp)
        mod = self._mod
        _o1, _o2 = mod._entries, mod._session_index
        mod._entries = fx.get("entries") or {}
        mod._session_index = fx.get("index") or {}
        try:
            return "true" if mod.has_pending(fx.get("session_key") or "") else "false"
        finally:
            mod._entries, mod._session_index = _o1, _o2

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
