import os
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config_env_refs.py"
    PY_FN = "_env_ref_lookup"
    C_FN = "config_py_env_ref_lookup"

    def call(self, inp, inputs, idx=0):
        os.environ["WC_LOOKUP_VAR"] = "lookval"
        result = self._fn(inp)
        return result if result is not None else "none"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
