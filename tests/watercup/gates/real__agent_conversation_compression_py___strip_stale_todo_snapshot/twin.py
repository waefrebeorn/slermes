"""twin for agent/conversation_compression.py:_strip_stale_todo_snapshot (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "agent/conversation_compression_scaffolding.py"
    PY_FN = "_strip_stale_todo_snapshot"
    C_FN = "_strip_stale_todo_snapshot"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
