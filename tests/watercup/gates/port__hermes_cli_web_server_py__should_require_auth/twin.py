'''twin for hermes_cli/web_server.py:should_require_auth.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server.py"
    PY_FN = "should_require_auth"
    C_FN = "ws40_should_require_auth_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.web_server")
        _orig = getattr(mod, "_LOOPBACK_HOST_VALUES", None)
        if _orig is not None:
            mod._LOOPBACK_HOST_VALUES = frozenset(fx.get("loopback_hosts") or [])
        try:
            return "true" if mod.should_require_auth(fx.get("host") or "", bool(fx.get("allow_public"))) else "false"
        finally:
            if _orig is not None:
                mod._LOOPBACK_HOST_VALUES = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
