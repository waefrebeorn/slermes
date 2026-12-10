'''twin for hermes_cli/nous_account.py:nous_policy_present.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/nous_account.py"
    PY_FN = "nous_policy_present"
    C_FN = "na34_policy_present_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import hermes_cli.auth as _auth
        mod = _sys.modules.get("hermes_cli.nous_account")
        _o1 = getattr(_auth, "get_provider_auth_state", None)
        _o2 = getattr(_auth, "_decode_jwt_claims", None)
        if fx.get("raises"):
            def _boom(*a, **k):
                raise RuntimeError("auth boom")
            if _o1 is not None: _auth.get_provider_auth_state = _boom
        else:
            if _o1 is not None: _auth.get_provider_auth_state = lambda p: ({"access_token": fx.get("access_token")} if fx.get("access_token") is not None else {})
            if _o2 is not None: _auth._decode_jwt_claims = lambda t: fx.get("claims")
        try:
            r = mod.nous_policy_present()
            return "null" if r is None else ("true" if r else "false")
        finally:
            if _o1 is not None: _auth.get_provider_auth_state = _o1
            if _o2 is not None: _auth._decode_jwt_claims = _o2

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
