'''twin for batch68:_nous_jwt_expires_at.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/auth.py'
    PY_FN = '_nous_jwt_expires_at'
    C_FN = 'auth68_jwt_expires_at_json'
    NORM_NONE = True

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import hermes_cli.auth_nous as _nm
        return _nm._nous_jwt_expires_at(fx.get('token'), fx.get('fallback'), fx.get('obtained_at'))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
