"""twin for agent/lsp/servers.py:ServerDef.matches."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/lsp/servers.py"
    PY_FN = "ServerDef.matches"
    C_FN = "lsp_server_matches"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.lsp.servers")
        sd = mod.ServerDef.__new__(mod.ServerDef)
        sd.extensions = tuple(fx.get("extensions") or ())
        return "true" if sd.matches(fx.get("path") or "") else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
