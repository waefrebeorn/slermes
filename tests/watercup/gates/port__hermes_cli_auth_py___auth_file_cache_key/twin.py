'''twin for hermes_cli/auth.py:_auth_file_cache_key.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/auth.py'
    PY_FN = '_auth_file_cache_key'
    C_FN = 'auth52_auth_file_cache_key_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1, _o2, _o3 = mod._auth_file_path, mod._resolved_key, mod.file_cache_version
        mod._auth_file_path = lambda: fx.get('path') or 'auth.json'
        mod._resolved_key = lambda p: fx.get('resolved') or ''
        def _vc(p):
            if fx.get('version') is None:
                raise OSError('missing')
            return tuple(fx.get('version'))
        mod.file_cache_version = _vc
        try:
            return mod._auth_file_cache_key()
        finally:
            mod._auth_file_path, mod._resolved_key, mod.file_cache_version = _o1, _o2, _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
