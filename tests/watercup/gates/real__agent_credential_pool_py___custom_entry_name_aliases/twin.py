'''twin for batch85:_custom_entry_name_aliases.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/credential_pool.py'
    PY_FN = '_custom_entry_name_aliases'
    C_FN = 'cp85_custom_entry_aliases_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import copy as _copy
        import json as _j
        return _j.dumps(sorted(self._mod._custom_entry_name_aliases(fx.get('norm_name') or '', _copy.deepcopy(fx.get('entry') or {}))))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
