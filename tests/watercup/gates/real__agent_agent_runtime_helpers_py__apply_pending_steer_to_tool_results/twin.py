'''twin for batch186:apply_pending_steer_to_tool_results.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/agent_runtime_helpers.py'
    PY_FN = 'apply_pending_steer_to_tool_results'
    C_FN = 'cc186_pending_steer_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, copy as _copy, json as _j
        _o1 = mod._ra
        _o2 = mod.steer_user_row
        _o3 = mod._requeue_pending_steer
        _cap = {'drained': False, 'requeued': False}
        def _drain():
            _cap['drained'] = True
            return fx.get('steer')
        _agent = _types.SimpleNamespace(_drain_pending_steer=_drain)
        mod._ra = lambda: _types.SimpleNamespace(logger=_types.SimpleNamespace(info=lambda *a, **k: None))
        mod.steer_user_row = lambda t: _copy.deepcopy(fx.get('steer_row'))
        mod._requeue_pending_steer = lambda agent, text: _cap.update(requeued=True)
        _msgs = _copy.deepcopy(fx.get('messages') or [])
        try:
            mod.apply_pending_steer_to_tool_results(_agent, _msgs, fx.get('num_tool_msgs') or 0)
            return f"{_j.dumps(_msgs, sort_keys=True)}|{_cap['requeued']}|{_cap['drained']}"
        finally:
            mod._ra = _o1
            mod.steer_user_row = _o2
            mod._requeue_pending_steer = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
