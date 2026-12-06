"""twin for hermes_cli/config.py:get_missing_config_fields.

Patches DEFAULT_CONFIG and load_config to the fixture pair
"CUR_JSON|DEF_JSON", then packs json.dumps(result).
"""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "get_missing_config_fields"
    C_FN = "cfg_get_missing_config_fields"

    def call(self, inp, inputs, idx=0):
        cur_s, def_s = inp.split("|", 1)
        current = json.loads(cur_s)
        defaults = json.loads(def_s)
        saved_def = self._mod.DEFAULT_CONFIG
        saved_load = self._mod.load_config
        self._mod.DEFAULT_CONFIG = defaults
        self._mod.load_config = lambda: current
        try:
            result = self._fn()
        finally:
            self._mod.DEFAULT_CONFIG = saved_def
            self._mod.load_config = saved_load
        return json.dumps(result)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
