'''twin for batch205:_commit_registry.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/models_dev.py'
    PY_FN = '_commit_registry'
    C_FN = 'cc205_commit_registry_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j, time as _time
        _o1 = mod._save_disk_cache
        _o2 = _time.time
        _o3 = (mod._models_dev_cache, mod._models_dev_cache_time, mod._models_dev_retry_after)
        mod._save_disk_cache = lambda data, etag='': None
        _time.time = lambda: float(fx.get('now') or 0)
        try:
            mod._commit_registry(_copy.deepcopy(fx.get('data') or {}), etag=fx.get('etag') or '', where=fx.get('where') or '')
            return f"{_j.dumps(mod._models_dev_cache, sort_keys=True)}|{repr(mod._models_dev_cache_time)}|{mod._models_dev_retry_after}"
        finally:
            mod._save_disk_cache = _o1
            _time.time = _o2
            mod._models_dev_cache, mod._models_dev_cache_time, mod._models_dev_retry_after = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
