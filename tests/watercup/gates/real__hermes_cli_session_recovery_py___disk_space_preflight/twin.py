"""twin for hermes_cli/session_recovery.py:_disk_space_preflight (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "persistence/sqlite/admin/_recovery.py"
    PY_FN = "_disk_space_preflight"
    C_FN = "_disk_space_preflight"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
