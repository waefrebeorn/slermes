"""twin for hermes_cli/kanban_db.py:connect_closing (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_db_connect.py"
    PY_FN = "connect_closing"
    C_FN = "kdb_connect_path"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
