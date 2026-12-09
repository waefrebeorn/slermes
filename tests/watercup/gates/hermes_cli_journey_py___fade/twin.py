'''twin for hermes_cli/journey.py:_fade.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/journey.py"
    PY_FN = "_fade"
    C_FN = "jr_fade_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.journey")
        import importlib as _il
        orig = getattr(mod, "_palette", None)
        if orig is not None:
            mod._palette = lambda: {"bg": fx.get("bg") or ""}
        try:
            r = mod._fade(fx.get("base"), fx.get("alpha") if fx.get("alpha") is not None else 1.0)
            return "null" if r is None else r
        finally:
            if orig is not None:
                mod._palette = orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
