'''twin for batch205:_mark_stale_cache_grace.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/models_dev.py'
    PY_FN = '_mark_stale_cache_grace'
    C_FN = 'cc205_mark_grace_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import time as _time
        _o1 = _time.time
        _o2 = mod._models_dev_cache_time
        _o3 = mod._MODELS_DEV_CACHE_TTL
        _o4 = mod._MODELS_DEV_RETRY_DELAY
        mod._MODELS_DEV_CACHE_TTL = fx.get('ttl') or 14400
        mod._MODELS_DEV_RETRY_DELAY = fx.get('delay') or 300
        mod._models_dev_cache_time = float(fx.get('cache_time') or 0)
        _time.time = lambda: float(fx.get('now') or 0)
        try:
            mod._mark_stale_cache_grace()
            return repr(mod._models_dev_cache_time)
        finally:
            _time.time = _o1
            mod._models_dev_cache_time = _o2
            mod._MODELS_DEV_CACHE_TTL = _o3
            mod._MODELS_DEV_RETRY_DELAY = _o4

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
