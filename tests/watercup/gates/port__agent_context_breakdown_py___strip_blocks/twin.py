'''twin for agent/context_breakdown.py:_strip_blocks.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/context_breakdown.py"
    PY_FN = "_strip_blocks"
    C_FN = "cb_strip_blocks_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.context_breakdown")
        return mod._strip_blocks(fx.get("text") or "", *(fx.get("blocks") or []))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
