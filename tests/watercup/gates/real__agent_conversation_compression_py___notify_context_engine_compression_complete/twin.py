'''twin for batch154:_notify_context_engine_compression_complete.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_compression.py'
    PY_FN = '_notify_context_engine_compression_complete'
    C_FN = 'cc154_notify_complete_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        import agent.relay_runtime as _rr
        _o1 = _rr.SESSION_COORDINATOR
        _o2 = _rr.current_profile_key
        _o3 = mod._hand_off_metrics_segment
        _cap = []
        def _notify_seg(profile_key=None, session_id=None, old_session_id=None):
            _cap.append(('seg', profile_key, session_id, old_session_id))
            if fx.get('notify_raises'):
                raise RuntimeError('seg boom')
        _rr.SESSION_COORDINATOR = _types.SimpleNamespace(notify_session_compacted=_notify_seg)
        _rr.current_profile_key = lambda: fx.get('profile')
        def _handoff(old_id, new_id):
            if fx.get('handoff_raises'):
                raise RuntimeError('handoff boom')
            _cap.append(('handoff', old_id, new_id))
        mod._hand_off_metrics_segment = _handoff
        _kind = fx.get('callback_kind')
        if _kind == 'ok':
            _cb = lambda sid, boundary_reason=None, old_session_id=None, platform=None, conversation_id=None: _cap.append(('cb', sid, boundary_reason, old_session_id, platform, conversation_id))
            _comp = _types.SimpleNamespace(on_session_start=_cb)
        elif _kind == 'raises':
            def _cb2(sid, **kw):
                raise RuntimeError('cb boom')
            _comp = _types.SimpleNamespace(on_session_start=_cb2)
        else:
            _comp = _types.SimpleNamespace()
        _agent = _types.SimpleNamespace(context_compressor=_comp, platform=fx.get('platform'),
                                        _gateway_session_key=fx.get('gateway_key'))
        try:
            _r = mod._notify_context_engine_compression_complete(
                _agent, new_session_id=fx.get('new_session_id') or '', old_session_id=fx.get('old_session_id') or '')
            _cbargs = [c for c in _cap if c[0] == 'cb']
            if _cbargs:
                _c = _cbargs[0]
                return f"{_r}|{fx.get('profile')}|{_c[1]}|{_c[3]}|{_c[4]}|{_c[5]}"
            return f"{_r}|{fx.get('profile')}|{fx.get('new_session_id') or ''}|{fx.get('old_session_id') or ''}|{fx.get('platform') or 'cli'}|{fx.get('gateway_key')}"
        finally:
            _rr.SESSION_COORDINATOR = _o1
            _rr.current_profile_key = _o2
            mod._hand_off_metrics_segment = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
