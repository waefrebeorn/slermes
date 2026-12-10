'''twin for batch199:reset_cache_point_rejections.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/bedrock_adapter.py'
    PY_FN = 'reset_cache_point_rejections'
    C_FN = 'cc199_reset_rejections_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j
        _o1 = mod._CACHE_POINT_REJECTIONS
        mod._CACHE_POINT_REJECTIONS = {k: set(v) for k, v in (fx.get('rejections') or {}).items()}
        try:
            mod.reset_cache_point_rejections()
            return _j.dumps(mod._CACHE_POINT_REJECTIONS, sort_keys=True)
        finally:
            mod._CACHE_POINT_REJECTIONS = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
