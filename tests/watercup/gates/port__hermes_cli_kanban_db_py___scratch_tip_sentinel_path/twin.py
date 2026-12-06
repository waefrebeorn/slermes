"""twin for hermes_cli/kanban_db.py:_scratch_tip_sentinel_path (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_db_workspace.py"
    PY_FN = "_scratch_tip_sentinel_path"
    C_FN = "kdb_scratch_tip_sentinel_path"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
