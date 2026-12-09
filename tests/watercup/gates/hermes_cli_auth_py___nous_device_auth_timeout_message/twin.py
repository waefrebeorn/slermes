'''twin for hermes_cli/auth_device_flow.py:_nous_device_auth_timeout_message (identity-normalized).'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/auth_device_flow.py"
    PY_FN = "_nous_device_auth_timeout_message"
    C_FN = "auth_nous_device_auth_timeout_message_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.auth_device_flow")
        if mod is None or not hasattr(mod, "_nous_device_auth_timeout_message"):
            import importlib as _il
            mod = _il.import_module("hermes_cli.auth")
        r = mod._nous_device_auth_timeout_message(fx.get("portal_base_url"))
        return r.replace("hermes portal", "slermes portal")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
