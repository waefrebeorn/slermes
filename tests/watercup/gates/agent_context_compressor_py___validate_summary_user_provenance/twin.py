"""twin for agent/context_compressor.py:_validate_summary_user_provenance (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "_validate_summary_user_provenance"
    C_FN = "ctxc_u_validate_summary_user_provenance"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.context_compressor")
        fn = mod.ContextCompressor._validate_summary_user_provenance
        try:
            fn(fx.get("summary") or "", bool(fx.get("has_user_turn")))
            return "ok"
        except RuntimeError:
            return "raise"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
