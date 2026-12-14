'''twin for gateway/platforms/api_server.py:APIServerAdapter._check_auth.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/api_server.py'
    PY_FN = 'APIServerAdapter._check_auth'
    C_FN = 'as79_check_auth_json'
    NORM_NONE = True

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        from types import SimpleNamespace as _NS
        # aiohttp is optional in the sandbox: api_server sets web=None and _auth_failed_response
        # dies with 'NoneType' has no attribute 'json_response'. Stub the seam (json.dumps body,
        # status, headers) so the reference produces the response the port describes.
        if getattr(mod, "web", "missing") is None:
            class _Resp:
                def __init__(self, payload, status, headers):
                    self.status = status
                    self.text = _json.dumps(payload)
                    self.headers = dict(headers or {})
            mod.web = _NS(json_response=lambda payload, status=200, headers=None: _Resp(payload, status, headers))
        _cls = mod.APIServerAdapter
        _T = type('T79', (_cls,), {m: (lambda *a, **k: None) for m in getattr(_cls, '__abstractmethods__', ())})
        obj = object.__new__(_T)
        obj._expected_api_key = lambda: fx.get('expected_key')
        obj._request_audit_log_suffix = lambda req: ''
        _ovar = mod._api_request_profile
        mod._api_request_profile = _NS(get=lambda: fx.get('profile'))
        try:
            _req = _NS(headers={'Authorization': fx.get('auth_header') or ''})
            _resp = obj._check_auth(_req)
            return _resp.status if _resp is not None else None
        finally:
            mod._api_request_profile = _ovar

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
