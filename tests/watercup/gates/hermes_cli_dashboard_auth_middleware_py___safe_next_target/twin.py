'''twin for hermes_cli/dashboard_auth/middleware.py:_safe_next_target (request faked).'''
import types as _types

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/dashboard_auth/middleware.py"
    PY_FN = "_safe_next_target"
    C_FN = "da_safe_next_target_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.dashboard_auth.middleware")
        req = _types.SimpleNamespace(
            url=_types.SimpleNamespace(path=fx.get("path") or "", query=fx.get("query") or ""),
            headers={"x-forwarded-prefix": fx.get("prefix_header") or ""},
        )
        return mod._safe_next_target(req)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
