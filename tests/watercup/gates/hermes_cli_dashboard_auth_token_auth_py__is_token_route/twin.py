'''twin for hermes_cli/dashboard_auth/token_auth.py:is_token_route.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/dashboard_auth/token_auth.py"
    PY_FN = "is_token_route"
    C_FN = "dat_is_token_route_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.dashboard_auth.token_auth")
        routes = getattr(mod, "_token_routes", None)
        orig = set(routes) if isinstance(routes, (set, list)) else None
        if isinstance(routes, set):
            routes.clear(); routes.update(fx.get("routes") or [])
        elif isinstance(routes, list):
            routes[:] = list(fx.get("routes") or [])
        try:
            return "true" if mod.is_token_route(fx.get("path") or "") else "false"
        finally:
            if isinstance(routes, set) and orig is not None:
                routes.clear(); routes.update(orig)
            elif isinstance(routes, list) and orig is not None:
                routes[:] = list(orig)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
