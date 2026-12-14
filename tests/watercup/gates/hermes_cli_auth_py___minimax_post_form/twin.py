'''twin for batch54:_minimax_post_form.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/auth_minimax.py'
    PY_FN = '_minimax_post_form'
    C_FN = 'auth54_minimax_post_form_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import sys as _sys
        from types import SimpleNamespace as _NS
        import hermes_cli.auth_minimax as _mm
        class _Resp:
            def __init__(self, st):
                self.status_code = st
                self.reads = 0
            def read(self):
                self.reads += 1
        class _Client:
            def build_request(self, method, url, data=None, headers=None):
                self.method, self.url, self.data, self.headers = method, url, data, headers
                return _NS(kw=1)
            def send(self, req, stream=False):
                r = _Resp(fx.get('status_code') or 0)
                self.resp = r
                return r
        _cl = _Client()
        _r = _mm._minimax_post_form(_cl, fx.get('url') or '', data=fx.get('data') or {}, headers=fx.get('headers') or {})
        import json as _j
        return f"{_r.status_code}|read={_r.reads}|{_cl.method}:{_cl.url}|data={_j.dumps(_cl.data, sort_keys=True)}|headers={_j.dumps(_cl.headers, sort_keys=True)}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
