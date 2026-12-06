"""twin for cron/jobs.py:_ensure_cron_dir."""
import json
import tempfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_ensure_cron_dir"
    C_FN = "cronjobs_ensure_cron_dir_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        tmp = Path(tempfile.mkdtemp(prefix="wc_ensuredir_"))
        target = tmp / fx.get("path", "")
        if fx.get("pre"):
            target.parent.mkdir(parents=True, exist_ok=True)
        try:
            self._fn(target)
        except FileNotFoundError:
            return "raise"
        return "1" if target.exists() else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
