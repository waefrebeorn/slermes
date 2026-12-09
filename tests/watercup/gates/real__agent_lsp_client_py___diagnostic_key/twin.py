"""twin for agent/lsp/client.py:_diagnostic_key."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/lsp/client.py"
    PY_FN = "_diagnostic_key"
    C_FN = "w23_client_785ca6_diagnostic_key"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.lsp.client")
        return mod._diagnostic_key(fx.get("d") or {}).replace(chr(0), chr(92) + "0")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
