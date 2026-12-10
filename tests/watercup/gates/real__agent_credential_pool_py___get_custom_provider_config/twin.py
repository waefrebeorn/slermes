'''twin for batch228:_get_custom_provider_config.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/credential_pool.py'
    PY_FN = '_get_custom_provider_config'
    C_FN = 'cc228_get_custom_config_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j
        _o1 = mod._iter_custom_providers
        mod._iter_custom_providers = lambda config=None: iter(_copy.deepcopy(fx.get('providers') or []))
        try:
            _r = mod._get_custom_provider_config(fx.get('pool_key') or '')
            return _j.dumps(_r, sort_keys=True) if _r is not None else 'None'
        finally:
            mod._iter_custom_providers = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
