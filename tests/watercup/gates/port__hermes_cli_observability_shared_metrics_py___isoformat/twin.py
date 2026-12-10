'''twin for hermes_cli/observability/shared_metrics.py:_isoformat.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/observability/shared_metrics.py"
    PY_FN = "_isoformat"
    C_FN = "sm34_isoformat_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import datetime as _dt
        import hermes_cli.observability.shared_metrics as _sm
        _v = _dt.datetime.fromtimestamp(fx.get("ts") or 0.0, tz=_dt.timezone.utc)
        return _sm._isoformat(_v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
