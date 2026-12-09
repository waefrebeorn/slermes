'''twin for hermes_cli/heartbeat.py:HeartbeatState.is_due.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/heartbeat.py"
    PY_FN = "HeartbeatState.is_due"
    C_FN = "hb28_is_due_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import time as _time
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.heartbeat")
        _st = mod.HeartbeatState.from_json(_json.dumps(fx.get("state"))) if isinstance(fx.get("state"), dict) else None
        return "true" if (_st is not None and _st.is_due(now=fx.get("now") or 0.0)) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
