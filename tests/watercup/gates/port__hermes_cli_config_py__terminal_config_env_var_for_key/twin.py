'''twin for hermes_cli/config.py:terminal_config_env_var_for_key.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "terminal_config_env_var_for_key"
    C_FN = "cfg25_terminal_env_var_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.config")
        import hermes_cli.terminal_env as _te
        _orig = _te.TERMINAL_CONFIG_ENV_MAP
        _te.TERMINAL_CONFIG_ENV_MAP = fx.get("map") or {}
        try:
            r = mod.terminal_config_env_var_for_key(fx.get("key") or "")
        finally:
            _te.TERMINAL_CONFIG_ENV_MAP = _orig
        return "null" if r is None else r

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
