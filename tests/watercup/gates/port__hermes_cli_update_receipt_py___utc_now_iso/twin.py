'''twin for hermes_cli/update_receipt.py:_utc_now_iso.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/update_receipt.py"
    PY_FN = "_utc_now_iso"
    C_FN = "ur38_utc_now_iso_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import datetime as _dt
        mod = _sys.modules.get("hermes_cli.update_receipt")
        _orig = getattr(mod, "_utc_now_iso", None)
        _orig_dt = getattr(mod, "datetime", None)
        class _Fake(_dt.datetime):
            @classmethod
            def now(cls, tz = None):
                return _dt.datetime.fromtimestamp(fx.get("now") or 0.0, tz=_dt.timezone.utc)
        if _orig_dt is not None:
            mod.datetime = _Fake
            try:
                return mod._utc_now_iso()
            finally:
                mod.datetime = _orig_dt
        return _dt.datetime.fromtimestamp(fx.get("now") or 0.0, tz=_dt.timezone.utc).isoformat()

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
