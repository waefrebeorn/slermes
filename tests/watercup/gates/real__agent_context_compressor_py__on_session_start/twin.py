'''twin for batch355:on_session_start.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = 'on_session_start'
    C_FN = 'cc355_session_start_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j
        _calls = []
        class _Self(mod.ContextCompressor):
            def bind_session_state(self, session_db, session_id, persistence=None):
                _calls.append(['bind_session_state'])
            def _durable_read(self, method, label, conv, default, session_db=None, session_id=None, persistence=None):
                _calls.append(['durable_read', method])
                _vals = {'get_compression_fallback_streak': fx['parent']['streak'], 'get_compression_ineffective_count': fx['parent']['ineffective'], 'get_compression_overload_streak': fx['parent']['overload']}
                return (bool(fx.get('parent_found')), _vals.get(method)) if fx.get('parent_found') else (False, None)
            def _set_fallback_probe_at(self, value):
                _calls.append(['set_fallback_probe_at', value])
            def _persist_ineffective_compression_count(self):
                _calls.append(['persist_ineffective'])
            def _persist_consecutive_overload_aborts(self):
                _calls.append(['persist_overload'])
        _self = _Self.__new__(_Self)
        _prev = fx.get('prev') or {}
        _self._fallback_compression_streak = int(_prev.get('streak') or 0)
        _self._ineffective_compression_count = int((fx.get('child') or {}).get('ineffective') or 0)
        _self._consecutive_overload_aborts = int((fx.get('child') or {}).get('overload') or 0)
        _self._fallback_probe_at = int(_prev.get('probe_at') or 0)
        _base = mod.ContextCompressor.__bases__[0]
        _orig = getattr(_base, 'on_session_start', None)
        if _orig is not None:
            def _super_start(self, session_id, **kw):
                _calls.append(['super_on_session_start'])
            _base.on_session_start = _super_start
        try:
            _kw = {}
            if fx.get('boundary_reason') is not None:
                _kw['boundary_reason'] = fx.get('boundary_reason')
            if fx.get('old_session_id') is not None:
                _kw['old_session_id'] = fx.get('old_session_id')
            _self.on_session_start(fx.get('session_id') or '', **_kw)
            _all = [['super_on_session_start']] + [c for c in _calls if c != ['super_on_session_start']]
            return f"{_j.dumps(_all)}|{_self._fallback_compression_streak}|{_self._ineffective_compression_count}|{_self._consecutive_overload_aborts}"
        finally:
            if _orig is not None:
                _base.on_session_start = _orig

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
