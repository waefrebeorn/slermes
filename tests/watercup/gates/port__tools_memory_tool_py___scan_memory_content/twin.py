"""twin for tools/memory_tool.py:_scan_memory_content (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/memory_tool_store.py"
    PY_FN = "_scan_memory_content"
    C_FN = "memory_tool_scan_memory_content"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
