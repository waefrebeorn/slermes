'''twin for batch87:_is_auth_error.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/mcp/errors.py'
    PY_FN = '_is_auth_error'
    C_FN = 'ax87_is_auth_error_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        from types import SimpleNamespace as _NS
        class _FxAuth(Exception):
            pass
        class _FxHttp(_FxAuth):
            pass
        _o = mod._get_auth_error_types
        mod._get_auth_error_types = lambda: ((_FxAuth,), (_FxHttp,))
        try:
            _kind = fx.get('kind')
            if _kind == 'http':
                _exc = _FxHttp()
                _exc.response = _NS(status_code=fx.get('status'))
            elif _kind == 'auth':
                _exc = _FxAuth()
            else:
                _exc = RuntimeError('x')
            return str(mod._is_auth_error(_exc))
        finally:
            mod._get_auth_error_types = _o

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
