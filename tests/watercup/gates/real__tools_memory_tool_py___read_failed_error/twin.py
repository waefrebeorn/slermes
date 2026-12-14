"""twin for tools/memory_tool_store.py:_read_failed_error -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/memory_tool_store.py"
    PY_FN = "_read_failed_error"
    C_FN = "memory_tool_read_failed_error"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
