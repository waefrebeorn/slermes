'''twin for hermes_cli/heartbeat.py:HeartbeatManager.status_line.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/heartbeat.py"
    PY_FN = "HeartbeatManager.status_line"
    C_FN = "hb28_status_line_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import time as _time
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.heartbeat")
        _mgr = object.__new__(mod.HeartbeatManager)
        _mgr.session_id = "sess-fixture"
        _mgr._state = mod.HeartbeatState.from_json(_json.dumps(fx.get("state"))) if isinstance(fx.get("state"), dict) else None
        _orig = mod.time.time
        mod.time.time = lambda: fx.get("now") or 0.0
        try:
            return _mgr.status_line()
        finally:
            mod.time.time = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
