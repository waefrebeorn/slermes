"""twin for agent/model_metadata.py:_stale_pre_catalog_cache_entry."""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "_stale_pre_catalog_cache_entry"
    C_FN = "stale_pre_catalog_cache_entry"

    def call(self, inp, inputs, idx=0):
        spec = json.loads(inp)
        r = self._mod._stale_pre_catalog_cache_entry(spec.get("model", ""), int(spec.get("cached", 0)))
        return "1" if r else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
