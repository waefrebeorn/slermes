import json
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "_terminal_config_value_is_bridgeable"
    C_FN = "config_py_terminal_config_value_is_bridgeable"

    def call(self, inp, inputs, idx=0):
        key, val_s = inp.split("|", 1)
        return "1" if self._fn(key, json.loads(val_s)) else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
