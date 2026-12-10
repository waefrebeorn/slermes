'''twin for batch202:reset_discovery_cache.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/bedrock_adapter.py'
    PY_FN = 'reset_discovery_cache'
    C_FN = 'cc202_reset_discovery_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j
        _o1 = mod._discovery_cache
        mod._discovery_cache = _copy.deepcopy(fx.get('cache') or {})
        try:
            mod.reset_discovery_cache()
            return _j.dumps(mod._discovery_cache, sort_keys=True)
        finally:
            mod._discovery_cache = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
