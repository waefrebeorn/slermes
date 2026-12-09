'''twin for hermes_cli/active_sessions.py:resolve_max_concurrent_sessions.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/active_sessions.py"
    PY_FN = "resolve_max_concurrent_sessions"
    C_FN = "hermes_cli_active_sessions_resolve_max_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.active_sessions")
        r = mod.resolve_max_concurrent_sessions(fx.get("config"))
        return "null" if r is None else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
