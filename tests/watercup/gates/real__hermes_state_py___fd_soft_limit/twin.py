"""twin for hermes_state.py:_fd_soft_limit (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "persistence/sqlite/_state/readpool.py"
    PY_FN = "_fd_soft_limit"
    C_FN = "_fd_soft_limit"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
