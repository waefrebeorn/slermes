'''twin for batch112:_override_to_catalog_shape.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/models_dev.py'
    PY_FN = '_override_to_catalog_shape'
    C_FN = 'cc112_override_shape_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import json as _j
        _patch, _vision = mod._override_to_catalog_shape(_copy.deepcopy(fx.get('override') or {}))
        return f"{_j.dumps(_patch, sort_keys=True)}|{_vision}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
