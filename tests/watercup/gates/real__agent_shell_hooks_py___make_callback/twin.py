'''twin for batch215:_make_callback.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/shell_hooks.py'
    PY_FN = '_make_callback'
    C_FN = 'cc215_make_callback_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, copy as _copy, json as _j
        import agent.safe_worker_policy as _swp
        import tools.context as _ctx
        _o1 = _swp.safe_worker_enabled
        _o2 = _ctx.host_feature_enabled
        _o3 = mod._TOOL_EVENTS
        _o4 = mod._spawn
        _o5 = mod._serialize_payload
        _o6 = mod._evaluate_result
        _swp.safe_worker_enabled = lambda: bool(fx.get('safe_worker'))
        _ctx.host_feature_enabled = lambda name: bool(fx.get('host_feature'))
        mod._TOOL_EVENTS = set(fx.get('tool_events') or [])
        _spawned = []
        mod._spawn = lambda spec, payload: _spawned.append(payload) or {'ok': True}
        mod._serialize_payload = lambda event, kwargs: fx.get('payload_str') or ''
        mod._evaluate_result = lambda spec, r: _copy.deepcopy(fx.get('eval_result'))
        _spec = _types.SimpleNamespace(event=fx.get('event'), command=fx.get('command'),
                                       matches_tool=lambda name: bool(fx.get('matches')))
        try:
            _cb = mod._make_callback(_spec)
            _r = _cb(tool_name='bash')
            return f"{_j.dumps(_r, sort_keys=True)}|{bool(_spawned)}|{_cb.__name__}"
        finally:
            _swp.safe_worker_enabled = _o1
            _ctx.host_feature_enabled = _o2
            mod._TOOL_EVENTS = _o3
            mod._spawn = _o4
            mod._serialize_payload = _o5
            mod._evaluate_result = _o6

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
