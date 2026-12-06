"""twin for hermes_cli/kanban_db.py:_safe_which_no_cwd (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_db_dispatch.py"
    PY_FN = "_safe_which_no_cwd"
    C_FN = "kdb_safe_which_no_cwd"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
