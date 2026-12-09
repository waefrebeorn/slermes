"""twin for agent/context_compressor.py:_latest_user_task_snapshot (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "_latest_user_task_snapshot"
    C_FN = "ctxc_u_latest_user_task_snapshot"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        if isinstance(fx, dict) and fx.get("messages_hex"):
            fx = _json.loads(bytes.fromhex(fx["messages_hex"]).decode("utf-8"))
        mod = _sys.modules.get("agent.context_compressor")
        r = mod.ContextCompressor._latest_user_task_snapshot(fx)
        return r or ""

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
