import json
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "_greedy_literal_match"
    C_FN = "config_py_greedy_literal_match"

    def call(self, inp, inputs, idx=0):
        cont_s, parts_s = inp.split("|", 1)
        result = self._fn(json.loads(cont_s), json.loads(parts_s))
        if result is None:
            return "none|0"
        key, n = result
        return "%s|%d" % (key, n)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
