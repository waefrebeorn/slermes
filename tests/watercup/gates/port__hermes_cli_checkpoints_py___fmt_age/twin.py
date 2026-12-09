'''twin for hermes_cli/checkpoints.py:_fmt_age.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/checkpoints.py"
    PY_FN = "_fmt_age"
    C_FN = "ck_fmt_age_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.checkpoints")
        _orig = mod.time.time
        mod.time.time = lambda: fx.get("now") or 0.0
        try:
            return mod._fmt_age(fx.get("ts"))
        finally:
            mod.time.time = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
