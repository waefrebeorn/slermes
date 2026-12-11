'''twin for batch398:_resolve_max_concurrent_runs.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/api_server.py'
    PY_FN = '_resolve_max_concurrent_runs'
    C_FN = 'cc398_max_concurrent_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = getattr(mod.APIServerAdapter, '_resolve_api_server_int', None)
        if _o1 is not None:
            mod.APIServerAdapter._resolve_api_server_int = staticmethod(lambda key, default=0: int(fx.get('resolved') or 0))
        try:
            return str(mod.APIServerAdapter._resolve_max_concurrent_runs())
        finally:
            if _o1 is not None:
                mod.APIServerAdapter._resolve_api_server_int = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
