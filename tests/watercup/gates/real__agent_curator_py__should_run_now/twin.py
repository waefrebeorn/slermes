'''twin for batch218:should_run_now.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/curator.py'
    PY_FN = 'should_run_now'
    C_FN = 'cc218_should_run_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import agent.idle_schedule as _idle
        _o1 = mod.is_enabled
        _o2 = mod.is_paused
        _o3 = _idle.interval_due
        _o4 = mod.load_state
        _o5 = mod.get_interval_hours
        _o6 = mod.save_state
        mod.is_enabled = lambda: bool(fx.get('enabled'))
        mod.is_paused = lambda: bool(fx.get('paused'))
        mod.load_state = lambda: {}
        mod.get_interval_hours = lambda: 168
        mod.save_state = lambda data: None
        _called = []
        def _due(state, hours, now=None, save=None, seed_summary=None):
            _called.append(True)
            return bool(fx.get('due_result'))
        _idle.interval_due = _due
        try:
            _r = mod.should_run_now()
            return f"{_r}|{bool(_called)}"
        finally:
            mod.is_enabled = _o1
            mod.is_paused = _o2
            _idle.interval_due = _o3
            mod.load_state = _o4
            mod.get_interval_hours = _o5
            mod.save_state = _o6

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
