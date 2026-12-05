"""twin for agent/conversation_compression.py:_todo_snapshot_is_only_content (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "agent/conversation_compression_scaffolding.py"
    PY_FN = "_todo_snapshot_is_only_content"
    C_FN = "_todo_snapshot_is_only_content"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
