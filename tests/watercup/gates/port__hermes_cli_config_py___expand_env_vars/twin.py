"""twin for hermes_cli/config.py:_expand_env_vars. WC_TVAR=tval both sides."""
import json
import os
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "_expand_env_vars"
    C_FN = "config_py_expand_env_vars"

    def call(self, inp, inputs, idx=0):
        os.environ["WC_TVAR"] = "tval"
        result = self._fn(json.loads(inp))
        return json.dumps(result)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
