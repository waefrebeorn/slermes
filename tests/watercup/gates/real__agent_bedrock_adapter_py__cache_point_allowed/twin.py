'''twin for batch199:cache_point_allowed.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/bedrock_adapter.py'
    PY_FN = 'cache_point_allowed'
    C_FN = 'cc199_cache_allowed_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = mod._CACHE_POINT_REJECTIONS
        mod._CACHE_POINT_REJECTIONS = {k: set(v) for k, v in (fx.get('rejections') or {}).items()}
        try:
            return str(mod.cache_point_allowed(fx.get('model_id'), fx.get('placement')))
        finally:
            mod._CACHE_POINT_REJECTIONS = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
