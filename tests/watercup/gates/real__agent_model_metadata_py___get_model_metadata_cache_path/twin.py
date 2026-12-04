"""twin for agent/model_metadata.py:_get_model_metadata_cache_path."""
import json
import os

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "_get_model_metadata_cache_path"
    C_FN = "mm_get_model_metadata_cache_path"

    def call(self, inp, inputs, idx=0):
        os.environ["HERMES_HOME"] = json.loads(inp).get("home", "")
        return str(self._mod._get_model_metadata_cache_path()).replace("\\", "/")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
