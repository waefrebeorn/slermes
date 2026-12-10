'''twin for batch257:_conversation_history_for_session.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/api_server.py'
    PY_FN = '_conversation_history_for_session'
    C_FN = 'cc257_history_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, asyncio as _asyncio, copy as _copy
        _Sub = type('Sub', (mod.APIServerAdapter,), {})
        _obj = _Sub.__new__(_Sub)
        async def _ensure_async():
            return object()
        _obj._ensure_store_async = _ensure_async
        import json as _j
        _logs = []
        class _L:
            def warning(self, fmt, *a):
                _logs.append([fmt, *[str(x) for x in a]])
            def __getattr__(self, name):
                return lambda *a, **k: None
        _oL = getattr(mod, 'logger', None)
        mod.logger = _L()
        class _Msg:
            def __init__(self, data):
                self._data = data
            def as_openai_message(self):
                return _copy.deepcopy(self._data)
        class _Messages:
            async def read_conversation(self, sid):
                if fx.get('read_raises'):
                    raise RuntimeError('boom')
                return [_Msg(m) for m in (fx.get('messages') or [])]
        _store = None if fx.get('beside_none') else _types.SimpleNamespace(aio=_types.SimpleNamespace(messages=_Messages()))
        _obj._store_beside = lambda db: _store
        try:
            _r = _asyncio.run(_obj._conversation_history_for_session(fx.get('session_id') or ''))
            return f"{_j.dumps(_r, sort_keys=True)}|{_j.dumps(_logs, sort_keys=True)}"
        finally:
            if _oL is not None:
                mod.logger = _oL

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
