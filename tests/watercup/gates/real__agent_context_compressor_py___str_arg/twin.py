"""twin for agent/context_compressor.py:_str_arg."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "_str_arg"
    C_FN = "cc_str_arg"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.context_compressor")
        fn = getattr(mod, "_str_arg", None) or getattr(mod.ContextCompressor, "_str_arg")
        return fn(fx.get("args") or {}, fx.get("key") or "", fx.get("default") or "")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
