"""twin for persistence/sqlite/_state/dbfile.py:iter_deleted_sqlite_sidecar_holders -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "persistence/sqlite/_state/dbfile.py"
    PY_FN = "iter_deleted_sqlite_sidecar_holders"
    C_FN = "iter_deleted_sqlite_sidecar_holders"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
