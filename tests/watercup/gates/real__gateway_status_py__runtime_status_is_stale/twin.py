'''twin for batch401:runtime_status_is_stale.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/status.py'
    PY_FN = 'runtime_status_is_stale'
    C_FN = 'cc401_status_stale_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        _o1 = getattr(mod, '_marker_is_stale', None)
        if _o1 is not None:
            mod._marker_is_stale = lambda value, ttl: bool(fx.get('stale'))
        try:
            return str(mod.runtime_status_is_stale(_copy.deepcopy(fx.get('record'))))
        finally:
            if _o1 is not None:
                mod._marker_is_stale = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
