"""twin for agent/context_compressor.py:_find_latest_context_summary."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "_find_latest_context_summary"
    C_FN = "cc_find_context_summaries"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        if isinstance(fx, dict) and fx.get("messages_hex"):
            fx = _json.loads(bytes.fromhex(fx["messages_hex"]).decode("utf-8"))
        mod = _sys.modules.get("agent.context_compressor")
        fn = getattr(mod.ContextCompressor, "_find_latest_context_summary")
        r = fn(fx.get("messages") or [], fx.get("start") or 0, fx.get("end") or 0)
        return ("%d|%s" % r) if r[0] is not None else "null|"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
