'''twin for batch207:_generate_pkce.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/anthropic_credentials.py'
    PY_FN = '_generate_pkce'
    C_FN = 'cc207_pkce_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import secrets as _secrets
        _o1 = _secrets.token_bytes
        _secrets.token_bytes = lambda n: bytes.fromhex(fx.get('random_hex') or '')
        try:
            _v, _c = mod._generate_pkce()
            return f"{_v}|{_c}"
        finally:
            _secrets.token_bytes = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
