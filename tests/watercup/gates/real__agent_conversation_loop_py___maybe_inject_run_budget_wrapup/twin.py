'''twin for batch142:_maybe_inject_run_budget_wrapup.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_loop.py'
    PY_FN = '_maybe_inject_run_budget_wrapup'
    C_FN = 'cc142_maybe_inject_wrapup_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        import copy as _copy
        import json as _j
        import time as _time
        _agent = _types.SimpleNamespace(run_budget_seconds=fx.get('budget'), _run_budget_started_at=fx.get('started'),
                                        _run_budget_wrapup_injected=bool(fx.get('already')))
        _ot = _time.time
        _time.time = lambda: fx.get('now') or 0.0
        _msgs = _copy.deepcopy(fx.get('messages') or [])
        try:
            _r = mod._maybe_inject_run_budget_wrapup(_agent, _msgs)
            return f"{_r}|{_j.dumps(_msgs, sort_keys=True)}|{_agent._run_budget_wrapup_injected}"
        finally:
            _time.time = _ot

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
