'''twin for hermes_cli/auth.py:_nous_invoke_jwt_is_usable.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/auth_nous.py'
    PY_FN = '_nous_invoke_jwt_is_usable'
    C_FN = 'auth52_nous_invoke_jwt_is_usable_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        _mod = self._mod
        import sys as _sys
        import time as _time
        _nm = _sys.modules.get('hermes_cli.auth_nous')
        _orig_t = _time.time
        _time.time = lambda: float(fx.get('now') or 0)
        try:
            fn = _nm._nous_invoke_jwt_is_usable if _nm is not None else _mod._nous_invoke_jwt_is_usable
            return fn(fx.get('token'), scope=fx.get('scope'), expires_at=fx.get('expires_at'), obtained_at=fx.get('obtained_at'), min_ttl_seconds=fx.get('min_ttl_seconds', 120))
        finally:
            _time.time = _orig_t

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
