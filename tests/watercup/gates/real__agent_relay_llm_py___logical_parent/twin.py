'''twin for batch176:_logical_parent.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/relay_llm.py'
    PY_FN = '_logical_parent'
    C_FN = 'cc176_logical_parent_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        import threading as _threading
        import agent.relay_runtime as _arr
        _o1 = _arr.active_turn
        _o2 = _arr.runtime_metadata
        _o3 = mod.relay_runtime
        _runtime = _types.SimpleNamespace(relay=_types.SimpleNamespace(scope=_types.SimpleNamespace(push=None), ScopeType=_types.SimpleNamespace(Function='F')), runtime_id='rt1')
        _runtime.run_in_session = lambda session, push, scope, st, handle=None, input=None, metadata=None: fx.get('handle_value')
        _turn = None
        if fx.get('turn_kind') == 'ok':
            _turn = _types.SimpleNamespace(
                lease=_types.SimpleNamespace(host=_runtime if fx.get('host_match') else object()),
                closed=bool(fx.get('closed')),
                logical_llm_calls={} if fx.get('existing_handle') is None else {'req1': fx.get('existing_handle')},
                finalize_lock=_threading.Lock(), logical_llm_lock=_threading.Lock())
        _arr.active_turn = lambda sid=None: _turn
        _arr.runtime_metadata = lambda rid, **kw: fx.get('runtime_md') or {}
        try:
            _session = _types.SimpleNamespace(session_id='s1')
            _r = mod._logical_parent(_runtime, _session, 'parent-handle', fx.get('metadata'))
            if _r is None:
                return 'None'
            _t, _h, _rid = _r
            _created = 'created' if not fx.get('existing_handle') else 'existing'
            if _created == 'created':
                _md = (fx.get('runtime_md') or {})
                import json as _j
                return f"{_h}|{_rid}|created|{(_r and (fx.get('metadata') or {}).get('call_role')) or 'primary'}|{_j.dumps(_md, sort_keys=True)}"
            return f"{_h}|{_rid}|existing"
        finally:
            _arr.active_turn = _o1
            _arr.runtime_metadata = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
