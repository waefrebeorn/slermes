'''twin for batch226:get_pool_strategy.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/credential_pool.py'
    PY_FN = 'get_pool_strategy'
    C_FN = 'cc226_get_strategy_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        _o1 = mod._load_config_safe
        mod._load_config_safe = lambda: _copy.deepcopy(fx.get('config'))
        try:
            return mod.get_pool_strategy(fx.get('provider') or '')
        finally:
            mod._load_config_safe = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
