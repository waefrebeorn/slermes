"""twin for agent/context_compressor.py:_estimate_msg_budget_tokens."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "_estimate_msg_budget_tokens"
    C_FN = "cc_micro_compact_estimate_msg_budget_tokens"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        msg = _json.loads(inp)
        mod = _sys.modules.get("agent.context_compressor")
        return str(mod._estimate_msg_budget_tokens(msg))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
