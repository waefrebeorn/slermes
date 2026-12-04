"""twin for agent/model_metadata.py:_extract_first_int (payload, keys)."""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "_extract_first_int"
    C_FN = "extract_first_int"

    def call(self, inp, inputs, idx=0):
        case = json.loads(inp) if isinstance(inp, str) else inp
        r = self._mod._extract_first_int(case.get("payload") or {}, tuple(case.get("keys") or ()))
        return "null" if r is None else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
