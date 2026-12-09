'''twin for hermes_cli/config.py:_env_line_defines_key.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "_env_line_defines_key"
    C_FN = "cfg25_env_line_defines_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.config")
        _w = fx.get("is_windows")
        return "true" if mod._env_line_defines_key(fx.get("line") or "", fx.get("key") or "", is_windows=_w) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
