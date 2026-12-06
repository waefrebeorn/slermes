"""twin for hermes_state.py:finalize_orphaned_compression_sessions (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "persistence/sqlite/conversation/_store/compression.py"
    PY_FN = "finalize_orphaned_compression_sessions"
    C_FN = "finalize_orphaned_compression_sessions"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
