"""twin for hermes_cli/config.py:_get_nested.

Fixtures are "CFG_JSON|KEY"; _MISSING packs as "missing", else the
JSON dump (python-default separators).
"""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "_get_nested"
    C_FN = "config_py_get_nested"

    def call(self, inp, inputs, idx=0):
        cfg_s, key = inp.split("|", 1)
        result = self._fn(json.loads(cfg_s), key)
        if result is self._mod._MISSING:
            return "missing"
        return json.dumps(result)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
