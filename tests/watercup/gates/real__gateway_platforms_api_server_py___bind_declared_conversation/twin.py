'''twin for batch254:_bind_declared_conversation.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/api_server.py'
    PY_FN = '_bind_declared_conversation'
    C_FN = 'cc254_bind_declared_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, json as _j
        _logs = []
        class _L:
            def debug(self, fmt, *a, **k):
                _logs.append([fmt, *[str(x) for x in a]])
            def __getattr__(self, name):
                return lambda *a, **k: None
        _oL = getattr(mod, 'logger', None)
        mod.logger = _L()
        import types as _types
        _Sub = type('Sub', (mod.APIServerAdapter,), {})
        _obj = _Sub.__new__(_Sub)
        try:
            _obj.name = fx.get('name') or ''
        except Exception:
            pass
        _store_obj = _types.SimpleNamespace() if fx.get('store_present') else None
        _obj._ensure_store = lambda: _store_obj
        _obj.gateway_runner = _types.SimpleNamespace(
            session_authority=object() if fx.get('authority') else None)
        _calls = []
        def _get(sid):
            _calls.append(['get', sid])
            if fx.get('get_raises'):
                raise RuntimeError('boom')
            if not fx.get('existing_row'):
                return None
            return _types.SimpleNamespace(session_key=fx.get('existing_key'))
        def _record(sid, source=None, session_key=None, include_compression_ancestors=False):
            _calls.append(['record', sid, source, session_key, include_compression_ancestors])
            if fx.get('record_raises'):
                raise RuntimeError('boom')
        _store = None
        if not fx.get('beside_none'):
            _store = _types.SimpleNamespace(
                sessions=_types.SimpleNamespace(get=_get),
                routing=_types.SimpleNamespace(record_session_peer=_record))
        _obj._store_beside = lambda db: _store
        try:
            _obj._bind_declared_conversation(fx.get('session_id'), fx.get('key'))
            return f"{_j.dumps(_calls, sort_keys=True)}|{_j.dumps(_logs, sort_keys=True)}"
        finally:
            if _oL is not None:
                mod.logger = _oL

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
