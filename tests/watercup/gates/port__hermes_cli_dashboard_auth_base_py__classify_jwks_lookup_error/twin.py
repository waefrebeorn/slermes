'''twin for hermes_cli/dashboard_auth/base.py:classify_jwks_lookup_error.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/dashboard_auth/base.py"
    PY_FN = "classify_jwks_lookup_error"
    C_FN = "dab25_classify_jwks_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import jwt as _jwt
        mod = _sys.modules.get("hermes_cli.dashboard_auth.base")
        _et = fx.get("exc_type") or ""
        _msg = fx.get("message") or ""
        if _et == "connection":
            _e = _jwt.PyJWKClientConnectionError(_msg)
        elif _et == "decode":
            _e = _jwt.DecodeError(_msg)
        elif _et == "jwkset":
            _e = _jwt.PyJWKSetError(_msg)
        elif _et == "jwkclient_kid":
            _e = _jwt.PyJWKClientError(mod._JWKS_KID_MISS + ": abc")
        elif _et == "jwkclient_other":
            _e = _jwt.PyJWKClientError(_msg)
        elif _et == "invalid_token":
            _e = _jwt.InvalidTokenError(_msg)
        else:
            _e = RuntimeError(_msg)
        _r = mod.classify_jwks_lookup_error(_e)
        return type(_r).__name__ + ":" + str(_r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
