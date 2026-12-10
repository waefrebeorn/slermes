'''twin for batch191:_reset_for_tests.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/proxy_sources/iron_proxy.py'
    PY_FN = '_reset_for_tests'
    C_FN = 'cc191_reset_tests_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j
        _o1 = mod._VERSION_CACHE
        _o2 = mod._proxy_nonce
        mod._VERSION_CACHE = _copy.deepcopy(fx.get('cache') or {})
        mod._proxy_nonce = _copy.deepcopy(fx.get('nonce'))
        try:
            mod._reset_for_tests()
            _n = mod._proxy_nonce
            return f"{_j.dumps(mod._VERSION_CACHE, sort_keys=True)}|{'None' if _n is None else str(_n)}"
        finally:
            mod._VERSION_CACHE = _o1
            mod._proxy_nonce = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
