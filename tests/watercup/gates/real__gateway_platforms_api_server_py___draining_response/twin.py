'''twin for gateway/platforms/api_server.py:APIServerAdapter._draining_response.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/api_server.py'
    PY_FN = 'APIServerAdapter._draining_response'
    C_FN = 'as79_draining_response_json'
    NORM_NONE = True

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _cls = mod.APIServerAdapter
        _T = type('T79', (_cls,), {m: (lambda *a, **k: None) for m in getattr(_cls, '__abstractmethods__', ())})
        obj = object.__new__(_T)
        obj._gateway_is_draining = lambda: bool(fx.get('draining'))
        _resp = obj._draining_response()
        if _resp is None:
            return None
        return f"{_resp.status}|{_resp.text}|{_resp.headers.get('Retry-After', '')}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
