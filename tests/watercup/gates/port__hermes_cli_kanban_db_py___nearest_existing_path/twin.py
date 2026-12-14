"""twin for hermes_cli/kanban_db_workspace.py:_nearest_existing_path -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_db_workspace.py"
    PY_FN = "_nearest_existing_path"
    C_FN = "kdb_nearest_existing_path"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
