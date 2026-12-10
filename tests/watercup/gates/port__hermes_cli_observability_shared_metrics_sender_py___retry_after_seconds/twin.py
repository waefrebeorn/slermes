'''twin for hermes_cli/observability/shared_metrics_sender.py:_retry_after_seconds.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/observability/shared_metrics_sender.py"
    PY_FN = "_retry_after_seconds"
    C_FN = "snd35_retry_after_seconds_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = None
        for _m in list(_sys.modules.values()):
            if _m is not None and getattr(_m, "__file__", "") and "shared_metrics_sender" in _m.__file__:
                mod = _m
                break
        if mod is None:
            mod = _sys.modules.get("hermes_cli.observability.shared_metrics_sender")
        _orig = getattr(mod, "parse_retry_after_seconds", None)
        if _orig is not None:
            mod.parse_retry_after_seconds = lambda v: fx.get("seconds")
        try:
            return str(mod._retry_after_seconds("x", fx.get("default") or 0))
        finally:
            if _orig is not None:
                mod.parse_retry_after_seconds = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
