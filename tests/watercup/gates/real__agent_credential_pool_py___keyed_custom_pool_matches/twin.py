'''twin for batch227:_keyed_custom_pool_matches.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/credential_pool.py'
    PY_FN = '_keyed_custom_pool_matches'
    C_FN = 'cc227_keyed_matches_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        _o1 = mod._iter_custom_providers
        def _iter(config=None):
            if fx.get('iter_raises'):
                raise RuntimeError('boom')
            return iter(_copy.deepcopy(fx.get('providers') or []))
        mod._iter_custom_providers = _iter
        try:
            return mod._keyed_custom_pool_matches(fx.get('pool_provider') or '',
                                                  fx.get('provider_norm') or '',
                                                  fx.get('base_url'))
        finally:
            mod._iter_custom_providers = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
