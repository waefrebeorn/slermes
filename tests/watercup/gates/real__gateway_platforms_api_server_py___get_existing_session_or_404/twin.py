'''twin for batch257:_get_existing_session_or_404.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/api_server.py'
    PY_FN = '_get_existing_session_or_404'
    C_FN = 'cc257_get404_json'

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
        _o1 = getattr(mod, '_error_response', None)
        if _o1 is not None:
            mod._error_response = lambda msg, status=400, **k: f"ERR:{status}:{msg}"
        _sess_obj = None
        if fx.get('session') is not None:
            _sess_obj = _types.SimpleNamespace(**_copy.deepcopy(fx.get('session')))
        class _Sessions:
            async def get(self, sid):
                return _sess_obj
        _store = None if fx.get('beside_none') else _types.SimpleNamespace(aio=_types.SimpleNamespace(sessions=_Sessions()))
        _obj._store_beside = lambda db: _store
        try:
            _row, _resp = _asyncio.run(_obj._get_existing_session_or_404(fx.get('session_id') or ''))
            import json as _j
            _row_s = _j.dumps(_row, sort_keys=True) if _row is not None else 'None'
            return f"{_row_s}|{_resp if _resp is not None else 'None'}"
        finally:
            if _o1 is not None:
                mod._error_response = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
