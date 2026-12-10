'''twin for hermes_cli/observability/shared_metrics.py:_utc_now.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/observability/shared_metrics.py"
    PY_FN = "_utc_now"
    C_FN = "sm34_utc_now_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import datetime as _dt
        import hermes_cli.observability.shared_metrics as _sm
        _orig = getattr(_sm, "datetime", None)
        class _Fake(_dt.datetime):
            @classmethod
            def now(cls, tz = None):
                return _dt.datetime.fromtimestamp(fx.get("now") or 0.0, tz=_dt.timezone.utc)
        if _orig is not None:
            _sm.datetime = _Fake
        try:
            return _sm._utc_now().isoformat().replace("+00:00", "Z")
        finally:
            if _orig is not None:
                _sm.datetime = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
