"""twin for tools/delegate_tool.py:_subagent_stop_tool_call_history (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase
import json as _j



class _Twin(TwinBase):
    PY_MODULE = "agent/subagents/results.py"
    PY_FN = "_subagent_stop_tool_call_history"
    C_FN = "dlg_subagent_stop_tool_call_history"

    def norm(self, c, result):
        import inspect as _ic
        if _ic.iscoroutine(result):
            import asyncio as _aio
            result = _aio.run(result)
        c.valstr(_j.dumps(result, sort_keys=True, separators=(",", ":")) if result is not None else "null")


_t = _Twin()
trace = _t.trace
run = _t.run
