'''twin for hermes_cli/session_export.py:_format_timestamp.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/session_export.py"
    PY_FN = "_format_timestamp"
    C_FN = "sex36_format_timestamp_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.session_export")
        _orig = getattr(mod, "coerce_epoch", None)
        if _orig is not None:
            mod.coerce_epoch = lambda v, session_id = None: fx.get("coerced")
        try:
            r = mod._format_timestamp(fx.get("value"))
            return "null" if r is None else r
        finally:
            if _orig is not None:
                mod.coerce_epoch = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
