'''twin for batch196:mint_proxy_token.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/proxy_sources/iron_proxy.py'
    PY_FN = 'mint_proxy_token'
    C_FN = 'cc196_mint_token_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import os as _os
        _o1 = _os.urandom
        _os.urandom = lambda n: bytes.fromhex(fx.get('random_hex') or '')
        try:
            _kw = {}
            if fx.get('prefix') is not None:
                _kw['prefix'] = fx['prefix']
            return mod.mint_proxy_token(**_kw)
        finally:
            _os.urandom = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
