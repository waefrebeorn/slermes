"""twin for hermes_cli/kanban_db.py:detect_crashed_workers (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_db_dispatch.py"
    PY_FN = "detect_crashed_workers"
    C_FN = "detect_crashed_workers"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
