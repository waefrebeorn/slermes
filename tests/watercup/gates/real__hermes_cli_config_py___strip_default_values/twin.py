import json
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "_strip_default_values"
    C_FN = "config_py_strip_default_values"

    def call(self, inp, inputs, idx=0):
        cfg_s, def_s, pres_s = inp.split("|", 2)
        preserve = {tuple(p) for p in json.loads(pres_s)}
        result = self._fn(json.loads(cfg_s), json.loads(def_s), preserve)
        return json.dumps(result)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
