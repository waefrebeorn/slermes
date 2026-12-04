"""twin for agent/model_metadata.py:_cache_file."""
import json
import os

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "_cache_file"
    C_FN = "mm_cache_file"

    def call(self, inp, inputs, idx=0):
        spec = json.loads(inp)
        os.environ["HERMES_HOME"] = spec.get("home", "")
        return str(self._mod._cache_file(spec.get("name", ""))).replace("\\", "/")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
