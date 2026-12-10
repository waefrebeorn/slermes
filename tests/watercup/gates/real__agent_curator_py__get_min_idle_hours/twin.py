'''twin for batch217:get_min_idle_hours.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/curator.py'
    PY_FN = 'get_min_idle_hours'
    C_FN = 'cc217_min_idle_hours_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        _o1 = mod._load_config
        mod._load_config = lambda: _copy.deepcopy(fx.get('config') or {})
        try:
            return repr(mod.get_min_idle_hours())
        finally:
            mod._load_config = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
