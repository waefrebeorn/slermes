"""twin for hermes_cli/session_recovery.py:_probe_populated_edge (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "persistence/sqlite/admin/_recovery.py"
    PY_FN = "_probe_populated_edge"
    C_FN = "_probe_populated_edge"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
