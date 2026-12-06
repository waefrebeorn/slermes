import json as _json
from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "resolve_turn_limit"
    C_FN = "resolve_turn_limit"
    def call(self, inp, inputs, idx=0):
        raw_s, _, dflt_s = inp.rpartition("|")
        return str(self._fn(_json.loads(raw_s), default=int(dflt_s)))
    def norm(self, c, result):
        c.valstr(result)
_t = _Twin()
trace = _t.trace
run = _t.run
