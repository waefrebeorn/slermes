'''twin for hermes_cli/goals.py:GoalManager.state.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/goals.py"
    PY_FN = "GoalManager.state"
    C_FN = "gl27_state_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import time as _time
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.goals")
        _mgr = object.__new__(mod.GoalManager)
        _mgr.session_id = "sess-fixture"
        _st = fx.get("state")
        _mgr._state = mod.GoalState.from_json(_json.dumps(_st)) if isinstance(_st, dict) else None
        _orig_t = mod.time.time
        mod.time.time = lambda: fx.get("now") or 0.0
        _orig_pa = mod._pid_alive
        _orig_sw = mod._session_waiting
        _orig_cd = mod.count_active_delegations
        mod._pid_alive = lambda pid: bool(fx.get("pid_alive"))
        mod._session_waiting = lambda sid: bool(fx.get("session_waiting"))
        mod.count_active_delegations = lambda sid: fx.get("delegations_live") or 0
        try:
            return 'null' if _mgr.state is None else _json.dumps(__import__('dataclasses').asdict(_mgr.state))
        finally:
            mod.time.time = _orig_t
            mod._pid_alive = _orig_pa
            mod._session_waiting = _orig_sw
            mod.count_active_delegations = _orig_cd

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
