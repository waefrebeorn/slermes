"""twin for agent/lsp/client.py:_end_position."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/lsp/client.py"
    PY_FN = "_end_position"
    C_FN = "lspc_end_position"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.lsp.client")
        return _json.dumps(mod._end_position(fx.get("text") or ""))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
