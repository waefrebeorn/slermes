"""twin for hermes_cli/session_recovery.py:_verify_recovered_database (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "persistence/sqlite/admin/_recovery.py"
    PY_FN = "_verify_recovered_database"
    C_FN = "_verify_recovered_database"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
