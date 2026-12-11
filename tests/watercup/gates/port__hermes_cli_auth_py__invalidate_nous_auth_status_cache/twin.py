'''twin for batch430:invalidate_nous_auth_status_cache.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/auth.py'
    PY_FN = 'invalidate_nous_auth_status_cache'
    C_FN = 'cc430_invalidate_cache_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = getattr(mod, '_nous_auth_status_cache', None)
        mod._nous_auth_status_cache = fx.get('before')
        try:
            mod.invalidate_nous_auth_status_cache()
            return str(mod._nous_auth_status_cache)
        finally:
            mod._nous_auth_status_cache = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
