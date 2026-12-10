'''twin for batch199:cache_point_rejection_placement.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/bedrock_adapter.py'
    PY_FN = 'cache_point_rejection_placement'
    C_FN = 'cc199_rejection_placement_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _r = mod.cache_point_rejection_placement(Exception(fx.get('exc_str') or ''))
        return 'None' if _r is None else str(_r)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
