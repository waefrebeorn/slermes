"""twin for cron/jobs.py:ensure_dirs."""
import json
import tempfile
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "ensure_dirs"
    C_FN = "cronjobs_ensure_dirs"

    def call(self, inp, inputs, idx=0):
        mod = self._mod
        tmp = tempfile.mkdtemp(prefix="wc_ensure_")
        cron_dir = Path(tmp) / "cron"
        store = mod._CronStorePaths(cron_dir, cron_dir / "jobs.json", cron_dir / "output")
        saved = mod._current_cron_store
        try:
            mod._current_cron_store = lambda: store
            self._fn()
            return "%d:%d" % (1 if cron_dir.exists() else 0, 1 if (cron_dir / "output").exists() else 0)
        finally:
            mod._current_cron_store = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
