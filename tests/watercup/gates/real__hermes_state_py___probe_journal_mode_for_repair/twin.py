"""twin for persistence/sqlite/_state/repair.py:_probe_journal_mode_for_repair -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "persistence/sqlite/_state/repair.py"
    PY_FN = "_probe_journal_mode_for_repair"
    C_FN = "probe_journal_mode_for_repair"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
