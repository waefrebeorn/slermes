"""twin for agent/lsp/client.py:_dedupe."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/lsp/client.py"
    PY_FN = "_dedupe"
    C_FN = "w23_client_785ca6_dedupe"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.lsp.client")
        r = mod._dedupe(*(fx.get("lists") or []))
        return ";".join(str(d.get("message") or "") for d in r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
