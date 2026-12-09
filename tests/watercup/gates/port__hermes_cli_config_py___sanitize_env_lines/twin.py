'''twin for hermes_cli/config.py:_sanitize_env_lines.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "_sanitize_env_lines"
    C_FN = "cfg25_sanitize_env_lines_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.config")
        return "".join(mod._sanitize_env_lines(fx.get("lines") or []))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
