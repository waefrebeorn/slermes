"""twin for cron/jobs.py:_current_cron_store."""
import json
import sys
import tempfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_current_cron_store"
    C_FN = "cronjobs_current_cron_store_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_override = mod._cron_store_override.get()
        saved_consts = (mod.CRON_DIR, mod.JOBS_FILE, mod.OUTPUT_DIR, mod._IMPORT_STORE)
        saved_home = mod.get_hermes_home
        saved_hdir = getattr(mod, "HERMES_DIR", None)
        try:
            if fx.get("override"):
                from pathlib import Path as _P
                mod._cron_store_override.set(mod._CronStorePaths(_P(fx["override"]), _P(fx["override"]) / "jobs.json", _P(fx["override"]) / "output"))
            else:
                mod._cron_store_override.set(None)
            _cd = Path(fx["constants"])
            mod.CRON_DIR = _cd
            mod.JOBS_FILE = _cd / "jobs.json"
            mod.OUTPUT_DIR = _cd / "output"
            _snap = Path(fx["snapshot"])
            mod._IMPORT_STORE = mod._CronStorePaths(_snap, _snap / "jobs.json", _snap / "output")
            mod.get_hermes_home = lambda: Path(fx["home"])
            if saved_hdir is not None:
                mod.HERMES_DIR = Path(fx["hermes_dir"])
            return str(mod._current_cron_store().cron_dir).replace("\\", "/")
        finally:
            mod._cron_store_override.set(saved_override)
            mod.CRON_DIR, mod.JOBS_FILE, mod.OUTPUT_DIR, mod._IMPORT_STORE = saved_consts
            mod.get_hermes_home = saved_home
            if saved_hdir is not None:
                mod.HERMES_DIR = saved_hdir

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
