'''twin for hermes_cli/observability/shared_metrics_sender.py:_utc_now.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/observability/shared_metrics_sender.py"
    PY_FN = "_utc_now"
    C_FN = "snd35_utc_now_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import datetime as _dt
        mod = None
        for _m in list(_sys.modules.values()):
            if _m is not None and getattr(_m, "__file__", "") and "shared_metrics_sender" in _m.__file__:
                mod = _m
                break
        if mod is None:
            mod = _sys.modules.get("hermes_cli.observability.shared_metrics_sender")
        _orig = getattr(mod, "_utc_now", None)
        if _orig is not None:
            mod._utc_now = lambda: _dt.datetime.fromtimestamp(fx.get("now") or 0.0, tz=_dt.timezone.utc)
        try:
            return mod._utc_now().isoformat().replace("+00:00", "Z")
        finally:
            if _orig is not None:
                mod._utc_now = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
