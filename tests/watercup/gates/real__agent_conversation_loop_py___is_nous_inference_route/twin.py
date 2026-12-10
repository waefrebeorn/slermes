'''twin for batch139:_is_nous_inference_route.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_loop.py'
    PY_FN = '_is_nous_inference_route'
    C_FN = 'cc139_is_nous_route_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = mod.base_url_host_matches
        mod.base_url_host_matches = lambda url, host: bool(fx.get('host_matches'))
        try:
            return str(mod._is_nous_inference_route(fx.get('provider'), fx.get('base_url')))
        finally:
            mod.base_url_host_matches = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
