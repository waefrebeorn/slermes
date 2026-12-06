"""twin for tools/mcp_tool.py:_wait_for_reconnect_or_shutdown (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/mcp/server_run.py"
    PY_FN = "_wait_for_reconnect_or_shutdown"
    C_FN = "mct_wait_for_reconnect_or_shutdown"

    def norm(self, c, result):
        import inspect as _ic
        if _ic.iscoroutine(result):
            import asyncio as _aio
            result = _aio.run(result)
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
