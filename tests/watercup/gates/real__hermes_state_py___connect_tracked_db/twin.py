"""twin for persistence/sqlite/_state/dbfile.py:_connect_tracked_db -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "persistence/sqlite/_state/dbfile.py"
    PY_FN = "_connect_tracked_db"
    C_FN = "hermes_state_connect_tracked_db"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
