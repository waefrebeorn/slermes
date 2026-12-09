"""twin for agent/context_compressor.py:_find_turn_pair_end."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "_find_turn_pair_end"
    C_FN = "cc_micro_find_turn_pair_end"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.context_compressor")
        obj = mod.ContextCompressor.__new__(mod.ContextCompressor)
        obj.quiet_mode = True
        fn = getattr(obj, "_find_turn_pair_end", None) or getattr(mod, "_find_turn_pair_end")
        return str(fn(fx.get("messages") or [], fx.get("user_idx") or 0))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
