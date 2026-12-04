"""twin for agent/model_metadata.py:_coerce_reasonable_int (value, minimum, maximum)."""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "_coerce_reasonable_int"
    C_FN = "coerce_reasonable_int"

    def call(self, inp, inputs, idx=0):
        case = json.loads(inp) if isinstance(inp, str) else inp
        kw = {}
        if case.get("minimum") is not None:
            kw["minimum"] = case["minimum"]
        if case.get("maximum") is not None:
            kw["maximum"] = case["maximum"]
        r = self._mod._coerce_reasonable_int(case.get("value"), **kw)
        return "null" if r is None else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
