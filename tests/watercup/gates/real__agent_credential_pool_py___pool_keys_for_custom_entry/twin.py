'''twin for batch85:_pool_keys_for_custom_entry.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/credential_pool.py'
    PY_FN = '_pool_keys_for_custom_entry'
    C_FN = 'cp85_pool_keys_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import copy as _copy
        import json as _j
        return _j.dumps(self._mod._pool_keys_for_custom_entry(fx.get('norm_name') or '', _copy.deepcopy(fx.get('entry') or {})))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
