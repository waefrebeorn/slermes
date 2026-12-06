import json
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "_phantom_sibling"
    C_FN = "config_py_phantom_sibling"

    def call(self, inp, inputs, idx=0):
        cont_s, part = inp.split("|", 1)
        result = self._fn(json.loads(cont_s), part)
        return result if result is not None else "none"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
