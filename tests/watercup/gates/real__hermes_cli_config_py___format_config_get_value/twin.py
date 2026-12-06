import json
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "_format_config_get_value"
    C_FN = "config_format_config_get_value_json"

    def call(self, inp, inputs, idx=0):
        mode, val_s = inp.split("|", 1)
        return self._fn(json.loads(val_s), as_json=(mode == "json"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
