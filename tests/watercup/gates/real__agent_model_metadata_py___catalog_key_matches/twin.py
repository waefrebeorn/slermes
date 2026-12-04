"""twin for agent/model_metadata.py:_catalog_key_matches."""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "_catalog_key_matches"
    C_FN = "mm_catalog_key_matches"

    def call(self, inp, inputs, idx=0):
        spec = json.loads(inp)
        return "1" if self._mod._catalog_key_matches(spec.get("key", ""), spec.get("model", "")) else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
