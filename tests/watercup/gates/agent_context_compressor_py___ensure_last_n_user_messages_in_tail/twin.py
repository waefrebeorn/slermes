"""twin for agent/context_compressor.py:_ensure_last_n_user_messages_in_tail."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "_ensure_last_n_user_messages_in_tail"
    C_FN = "cc_ensure_last_n_user_messages_in_tail"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.context_compressor")
        obj = mod.ContextCompressor.__new__(mod.ContextCompressor)
        obj.quiet_mode = True
        fn = getattr(obj, "_ensure_last_n_user_messages_in_tail", None) or getattr(mod, "_ensure_last_n_user_messages_in_tail")
        return str(fn(fx.get("messages") or [], fx.get("cut_idx") or 0, fx.get("head_end") or 0, fx.get("n") or 0))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
