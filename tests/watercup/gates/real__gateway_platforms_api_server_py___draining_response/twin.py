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
        # aiohttp is optional in the gate sandbox: api_server sets `web = None` when the
        # import fails, and _error_response then dies with
        # "'NoneType' object has no attribute 'json_response'". aiohttp's json_response
        # is json.dumps(body) + status + headers, which is exactly what the port emits.
        if getattr(mod, "web", "missing") is None:
            import types as _types

            class _Resp:
                def __init__(self, payload, status, headers):
                    self.status = status
                    self.text = _json.dumps(payload)
                    self.headers = dict(headers or {})

            mod.web = _types.SimpleNamespace(
                json_response=lambda payload, status=200, headers=None: _Resp(payload, status, headers))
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
