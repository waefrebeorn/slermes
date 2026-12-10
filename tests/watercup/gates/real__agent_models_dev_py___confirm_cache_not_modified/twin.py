'''twin for batch205:_confirm_cache_not_modified.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/models_dev.py'
    PY_FN = '_confirm_cache_not_modified'
    C_FN = 'cc205_confirm_not_modified_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, time as _time
        _o1 = mod._clear_etag
        _o2 = _time.time
        _o3 = (mod._models_dev_cache, mod._models_dev_cache_time, mod._models_dev_retry_after)
        _o4 = mod._MODELS_DEV_RETRY_DELAY
        _cleared = []
        mod._clear_etag = lambda: _cleared.append(True)
        mod._MODELS_DEV_RETRY_DELAY = fx.get('delay') or 300
        mod._models_dev_cache = _copy.deepcopy(fx.get('cache'))
        mod._models_dev_cache_time = float(fx.get('cache_time') or 0)
        mod._models_dev_retry_after = 0
        _time.time = lambda: float(fx.get('now') or 0)
        try:
            mod._confirm_cache_not_modified(where='test')
            return f"{repr(mod._models_dev_cache_time)}|{repr(mod._models_dev_retry_after)}|{bool(_cleared)}"
        finally:
            mod._clear_etag = _o1
            _time.time = _o2
            mod._models_dev_cache, mod._models_dev_cache_time, mod._models_dev_retry_after = _o3
            mod._MODELS_DEV_RETRY_DELAY = _o4

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
