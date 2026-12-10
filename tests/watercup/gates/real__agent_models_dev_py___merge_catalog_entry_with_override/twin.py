'''twin for batch112:_merge_catalog_entry_with_override.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/models_dev.py'
    PY_FN = '_merge_catalog_entry_with_override'
    C_FN = 'cc112_merge_catalog_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import json as _j
        return _j.dumps(mod._merge_catalog_entry_with_override(_copy.deepcopy(fx.get('raw') or {}), _copy.deepcopy(fx.get('override') or {})), sort_keys=True)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
