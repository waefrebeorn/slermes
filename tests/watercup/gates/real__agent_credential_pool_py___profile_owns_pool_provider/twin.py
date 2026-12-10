'''twin for batch226:_profile_owns_pool_provider.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/credential_pool.py'
    PY_FN = '_profile_owns_pool_provider'
    C_FN = 'cc226_profile_owns_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        _am = mod.auth_mod
        _o1 = _am._global_auth_file_path
        _o2 = mod._load_auth_store
        _am._global_auth_file_path = lambda: None if fx.get('global_none') else 'C:/auth.json'
        def _load():
            if fx.get('load_raises'):
                raise RuntimeError('boom')
            return _copy.deepcopy(fx.get('store') or {})
        mod._load_auth_store = _load
        try:
            return mod._profile_owns_pool_provider(fx.get('provider') or '')
        finally:
            _am._global_auth_file_path = _o1
            mod._load_auth_store = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
