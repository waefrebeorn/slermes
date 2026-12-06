"""twin for hermes_cli/config.py:_unset_nested.

Fixtures are "CFG_JSON|KEY"; pack dump(mutated cfg) + "|" + removed.
"""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "_unset_nested"
    C_FN = "config_py_unset_nested"

    def call(self, inp, inputs, idx=0):
        cfg_s, key = inp.split("|", 1)
        cfg = json.loads(cfg_s)
        removed = self._fn(cfg, key)
        return json.dumps(cfg) + "|" + ("1" if removed else "0")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
