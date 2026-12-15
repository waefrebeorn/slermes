"""twin for agent/secret_sources/onepassword.py::_refs_fingerprint.

The reference takes a DICT; the fixture is a JSON object. Passing the raw string made sorted(str) /
references[name] raise, so every Python cup was the same ERROR.
"""
import json as _json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/secret_sources/onepassword.py"
    PY_FN = "_refs_fingerprint"
    C_FN = "op_refs_fingerprint"

    def call(self, inp, inputs, idx=0):
        try:
            obj = _json.loads(inp) if isinstance(inp, str) else inp
        except Exception:
            obj = {}
        if not isinstance(obj, dict):
            obj = {}
        return self._fn({str(k): str(v) for k, v in obj.items()})

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
