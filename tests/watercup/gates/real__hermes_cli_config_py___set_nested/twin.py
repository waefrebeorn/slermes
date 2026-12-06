"""twin for hermes_cli/config.py:_set_nested (mutating).

Fixtures are "CFG_JSON|KEY|VALUE_JSON". Pack "ok<dump>" of the mutated
config (python-default JSON separators, matching libjson dumps) or
"err" when LIVE raises (C returns -1; error kind is not cupped).
"""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "_set_nested"
    C_FN = "config_py_set_nested"

    def call(self, inp, inputs, idx=0):
        cfg_s, rest = inp.split("|", 1)
        key, val_s = rest.split("|", 1)
        cfg = json.loads(cfg_s)
        value = json.loads(val_s)
        try:
            self._mod._set_nested(cfg, key, value)
        except Exception:
            return "err"
        return "ok" + json.dumps(cfg)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
