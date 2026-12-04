"""twin for agent/model_metadata.py:_get_context_cache_path (home dir as the argument)."""
import os

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "_get_context_cache_path"
    C_FN = "mm_get_context_cache_path"

    def call(self, inp, inputs, idx=0):
        os.environ["HERMES_HOME"] = inp
        return str(self._mod._get_context_cache_path()).replace("\\", "/")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
