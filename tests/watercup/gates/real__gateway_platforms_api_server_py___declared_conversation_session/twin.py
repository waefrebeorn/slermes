'''twin for batch254:_declared_conversation_session.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/api_server.py'
    PY_FN = '_declared_conversation_session'
    C_FN = 'cc254_declared_session_json'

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
        _store = None
        if not fx.get('beside_none'):
            def _latest(source=None, session_key=None):
                if fx.get('lookup_raises'):
                    raise RuntimeError('boom')
                if fx.get('found_session_id') is None:
                    return None
                return _types.SimpleNamespace(session=_types.SimpleNamespace(session_id=fx.get('found_session_id')))
            _store = _types.SimpleNamespace(routing=_types.SimpleNamespace(latest_session_for_peer=_latest))
        _obj._store_beside = lambda db: _store
        _had = 'gateway.session_api' in __import__('sys').modules
        _old = __import__('sys').modules.get('gateway.session_api')
        _fake_mod = _types.ModuleType('gateway.session_api')
        _fake_mod.declared_api_session = lambda db, key, persistence=None: fx.get('declared_result')
        __import__('sys').modules['gateway.session_api'] = _fake_mod
        try:
            _r = _obj._declared_conversation_session(fx.get('key'))
            return f"{_r if _r is not None else 'None'}|{_j.dumps(_logs, sort_keys=True)}"
        finally:
            if _oL is not None:
                mod.logger = _oL
            if _had:
                __import__('sys').modules['gateway.session_api'] = _old
            else:
                __import__('sys').modules.pop('gateway.session_api', None)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
