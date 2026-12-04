"""twin for agent/model_metadata.py:_add_model_aliases (in-place mutation)."""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "_add_model_aliases"
    C_FN = "add_model_aliases"

    def call(self, inp, inputs, idx=0):
        case = json.loads(inp) if isinstance(inp, str) else inp
        cache = dict(case.get("cache") or {})
        entry = case.get("entry") or {}
        self._mod._add_model_aliases(cache, case.get("model_id", ""), entry)
        return json.dumps(cache, separators=(",", ":"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
