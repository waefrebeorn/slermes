'''twin for batch439:check_api_server_requirements.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/api_server.py'
    PY_FN = 'check_api_server_requirements'
    C_FN = 'cc439_check_requirements_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = getattr(mod, 'AIOHTTP_AVAILABLE', None)
        mod.AIOHTTP_AVAILABLE = bool(fx.get('available'))
        try:
            return str(mod.check_api_server_requirements())
        finally:
            if _o1 is not None:
                mod.AIOHTTP_AVAILABLE = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
