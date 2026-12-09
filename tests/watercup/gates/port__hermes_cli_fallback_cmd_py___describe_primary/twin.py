'''twin for hermes_cli/fallback_cmd.py:_describe_primary.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/fallback_cmd.py"
    PY_FN = "_describe_primary"
    C_FN = "fb26_describe_primary_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.fallback_cmd")
        r = mod._describe_primary(fx.get("config") or {})
        return "null" if r is None else r

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
