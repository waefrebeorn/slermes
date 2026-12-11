'''twin for batch433:_force_close_async_httpx.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/auxiliary_client.py'
    PY_FN = '_force_close_async_httpx'
    C_FN = 'cc433_force_close_httpx_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, sys as _sys
        _fake = _types.ModuleType('httpx._client')
        class _CS:
            OPEN = 'OPEN'
            CLOSED = 'CLOSED'
        _fake.ClientState = _CS
        _saved = {}
        for _nm in ('httpx', 'httpx._client'):
            _saved[_nm] = _sys.modules.get(_nm)
        _sys.modules['httpx._client'] = _fake
        _inner = _types.SimpleNamespace(is_closed=bool(fx.get('inner_closed')), _state='OPEN') if fx.get('has_inner') else None
        _client = _types.SimpleNamespace(_client=_inner)
        try:
            mod._force_close_async_httpx(_client)
            return str(fx.get('has_inner') and not fx.get('inner_closed') and getattr(_inner, '_state', None) == 'CLOSED')
        finally:
            for _nm, _v in _saved.items():
                if _v is None:
                    _sys.modules.pop(_nm, None)
                else:
                    _sys.modules[_nm] = _v

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
