"""twin for hermes_cli/config.py:_normalize_max_turns_config.

Fixtures are single CFG_JSON values; pack dump(result) or "err" when
LIVE raises (C returns NULL).
"""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "_normalize_max_turns_config"
    C_FN = "config_py_normalize_max_turns"

    def call(self, inp, inputs, idx=0):
        cfg = json.loads(inp)
        try:
            result = self._mod._normalize_max_turns_config(cfg)
        except Exception:
            return "err"
        return json.dumps(result)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
