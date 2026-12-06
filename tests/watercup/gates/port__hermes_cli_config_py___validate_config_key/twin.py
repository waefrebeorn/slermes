"""twin for hermes_cli/config.py:_validate_config_key.

Fixtures are "KEY|RUNTIME|DEFAULTS_JSON". Patches DEFAULT_CONFIG and
config_runtime_keys.is_runtime_read_key; packs "<known>:<suggestion>".
"""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "_validate_config_key"
    C_FN = "config_validate_config_key_core"

    def call(self, inp, inputs, idx=0):
        key, rest = inp.split("|", 1)
        runtime_s, def_s = rest.split("|", 1)
        defaults = json.loads(def_s)
        import hermes_cli.config_runtime_keys as rk
        saved_def = self._mod.DEFAULT_CONFIG
        saved_rk = rk.is_runtime_read_key
        self._mod.DEFAULT_CONFIG = defaults
        rk.is_runtime_read_key = lambda parts: runtime_s == "1"
        try:
            known, suggestion = self._fn(key)
        finally:
            self._mod.DEFAULT_CONFIG = saved_def
            rk.is_runtime_read_key = saved_rk
        return "%d:%s" % (1 if known else 0, suggestion or "")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
