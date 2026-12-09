'''twin for hermes_cli/auth.py:nous_token_has_billing_scope (seam patched).'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/auth.py"
    PY_FN = "nous_token_has_billing_scope"
    C_FN = "auth_nous_billing_scope_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.auth")
        orig = getattr(mod, "get_provider_auth_state", None)
        if fx.get("raises"):
            def _boom(_name):
                raise RuntimeError("no state")
            mod.get_provider_auth_state = _boom
        else:
            mod.get_provider_auth_state = lambda _name: fx.get("state")
        try:
            return "true" if mod.nous_token_has_billing_scope() else "false"
        finally:
            if orig is not None:
                mod.get_provider_auth_state = orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
