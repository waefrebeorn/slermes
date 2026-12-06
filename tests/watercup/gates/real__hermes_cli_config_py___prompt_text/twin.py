import json
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "_prompt_text"
    C_FN = "config_py_prompt_text"

    def call(self, inp, inputs, idx=0):
        return self._fn(json.loads(inp))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
