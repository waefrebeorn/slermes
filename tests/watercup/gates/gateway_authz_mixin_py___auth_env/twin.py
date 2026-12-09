"""twin for gateway/platforms/_shared.py:platform_gate_env (alias _auth_env)."""
import os as _os

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/_shared.py"
    PY_FN = "platform_gate_env"
    C_FN = "gateway_authz_mixin_auth_env"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("gateway.platforms._shared")
        name = fx.get("name")
        old = _os.environ.get(name) if name else None
        try:
            if name:
                if fx.get("env") is None:
                    _os.environ.pop(name, None)
                else:
                    _os.environ[name] = fx["env"]
            return mod.platform_gate_env(name, fx.get("default") or "")
        finally:
            if name:
                if old is None:
                    _os.environ.pop(name, None)
                else:
                    _os.environ[name] = old

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
