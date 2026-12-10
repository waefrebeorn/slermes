'''twin for batch226:custom_provider_pool_key_candidates.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/credential_pool.py'
    PY_FN = 'custom_provider_pool_key_candidates'
    C_FN = 'cc226_key_candidates_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j
        import agent.custom_entry_pool as _cep
        _o1 = getattr(_cep, 'custom_entry_for_endpoint', None)
        def _entry(base_url, provider_name=None, config=None):
            _m = fx.get('match')
            if _m is None:
                return None
            return (str(_m[0]), _copy.deepcopy(_m[1]))
        if _o1 is not None:
            _cep.custom_entry_for_endpoint = _entry
        try:
            return _j.dumps(mod.custom_provider_pool_key_candidates(
                fx.get('base_url'), fx.get('provider_name')), sort_keys=True)
        finally:
            if _o1 is not None:
                _cep.custom_entry_for_endpoint = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
