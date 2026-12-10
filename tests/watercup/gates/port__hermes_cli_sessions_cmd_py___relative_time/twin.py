'''twin for hermes_cli/sessions_cmd.py:_relative_time.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/timefmt.py"
    PY_FN = "relative_time"
    C_FN = "scmd36_relative_time_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.timefmt")
        _o1 = getattr(mod, "coerce_epoch", None)
        _o2 = getattr(mod, "_time", None)
        import types as _types
        if _o1 is not None: mod.coerce_epoch = lambda v, session_id = None, field = None: fx.get("coerced")
        if _o2 is not None: mod._time = _types.SimpleNamespace(time=lambda: fx.get("now") or 0.0)
        try:
            return mod.relative_time(fx.get("ts"))
        finally:
            if _o1 is not None: mod.coerce_epoch = _o1
            if _o2 is not None: mod._time = _o2

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
