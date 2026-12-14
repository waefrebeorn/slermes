"""twin for tools/todo_tool.py:_cap_content -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/todo_tool.py"
    PY_FN = "_cap_content"
    C_FN = "todo_tool__cap_content"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
