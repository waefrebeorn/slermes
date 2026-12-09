"""twin for agent/context_compressor.py:_is_actionable_user_turn."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "_is_actionable_user_turn"
    C_FN = "cc_is_actionable_user_turn"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        msg = _json.loads(inp)
        mod = _sys.modules.get("agent.context_compressor")
        fn = getattr(mod, "_is_actionable_user_turn", None) or getattr(mod.ContextCompressor, "_is_actionable_user_turn")
        return "true" if fn(msg) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
