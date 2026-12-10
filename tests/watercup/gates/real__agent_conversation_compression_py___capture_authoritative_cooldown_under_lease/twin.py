'''twin for batch155:_capture_authoritative_cooldown_under_lease.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_compression_store.py'
    PY_FN = '_capture_authoritative_cooldown_under_lease'
    C_FN = 'cc155_capture_cooldown_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        import copy as _copy
        import json as _j
        from agent.context_compressor import ContextCompressor as _CC
        _o1 = mod._compressor_interface
        _o2 = _CC.get_active_compression_failure_cooldown
        if fx.get('store_present'):
            _raw = fx.get('raw') or {}
            _store = _types.SimpleNamespace(messages=_types.SimpleNamespace(
                read_compression_cooldown_snapshot=lambda sid: _types.SimpleNamespace(
                    present=_raw.get('present'), until=_raw.get('until'), error=_raw.get('error'))))
            mod._compressor_interface = lambda comp: _store
        else:
            mod._compressor_interface = lambda comp: None
        def _refresh(self, refresh=False):
            if fx.get('refresh_raises'):
                raise RuntimeError('boom')
            self._last_cooldown_refresh_was_authoritative = fx.get('authoritative_after')
            return None
        _CC.get_active_compression_failure_cooldown = _refresh
        _comp = object.__new__(_CC) if fx.get('is_context_compressor') else _types.SimpleNamespace()
        if fx.get('is_context_compressor'):
            _vals = _copy.deepcopy(fx.get('compressor_values') or {})
            _vals['_session_db'] = object() if fx.get('has_db') else None
            _vals['_session_id'] = 's1' if fx.get('has_session') else None
            _comp.__dict__.update(_vals)
        else:
            _comp._session_db = object()
            _comp._session_id = 's1'
        _snap = _copy.deepcopy(fx.get('snapshot') or {})
        try:
            _auth, _durable = mod._capture_authoritative_cooldown_under_lease(_comp, _snap)
            return f"{_auth}|{_j.dumps(_durable, sort_keys=True)}|{_j.dumps(_snap, sort_keys=True)}"
        finally:
            mod._compressor_interface = _o1
            _CC.get_active_compression_failure_cooldown = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
