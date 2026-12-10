'''twin for hermes_cli/journey.py:_resolve.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/journey.py"
    PY_FN = "_resolve"
    C_FN = "jo29_resolve_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.journey")
        _orig = mod._palette
        mod._palette = lambda: {"bg": fx.get("bg") or "", "accent": fx.get("style_base")}
        try:
            r = mod._resolve("accent", fx.get("alpha") or 0.0)
            return "null" if r is None else r
        finally:
            mod._palette = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
