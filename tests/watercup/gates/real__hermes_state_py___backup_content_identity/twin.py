"""twin for persistence/sqlite/_state/repair.py:_backup_content_identity -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "persistence/sqlite/_state/repair.py"
    PY_FN = "_backup_content_identity"
    C_FN = "backup_content_identity"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
