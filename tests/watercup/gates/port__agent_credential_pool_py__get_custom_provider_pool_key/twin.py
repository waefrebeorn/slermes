'''twin for batch85:get_custom_provider_pool_key.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/credential_pool.py'
    PY_FN = 'get_custom_provider_pool_key'
    C_FN = 'cp85_get_pool_key_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import agent.custom_entry_pool as _cep
        _o = _cep.custom_entry_for_endpoint
        _m = fx.get('match')
        _cep.custom_entry_for_endpoint = lambda *a, **k: (tuple(_m) if _m else None)
        try:
            _r = mod.get_custom_provider_pool_key(fx.get('base_url'), fx.get('provider_name'))
            return _r if isinstance(_r, str) else str(_r)
        finally:
            _cep.custom_entry_for_endpoint = _o

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
