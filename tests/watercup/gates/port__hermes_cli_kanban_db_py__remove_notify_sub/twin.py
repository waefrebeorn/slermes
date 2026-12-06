"""twin for hermes_cli/kanban_db.py:remove_notify_sub (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_db_notify.py"
    PY_FN = "remove_notify_sub"
    C_FN = "kdb_remove_notify_sub"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
