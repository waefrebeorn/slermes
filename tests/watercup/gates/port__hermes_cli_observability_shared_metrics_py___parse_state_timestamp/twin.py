'''twin for hermes_cli/observability/shared_metrics.py:SharedMetricsStore._parse_state_timestamp.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/observability/shared_metrics.py"
    PY_FN = "SharedMetricsStore._parse_state_timestamp"
    C_FN = "sm34_parse_state_timestamp_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import hermes_cli.observability.shared_metrics as _sm
        r = _sm.SharedMetricsStore._parse_state_timestamp(fx.get("value"))
        return "null" if r is None else repr(r.timestamp())

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
