"""twin for cron/jobs.py:_preserve_file_ownership."""
import json
import tempfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_preserve_file_ownership"
    C_FN = "cronjobs_preserve_file_ownership_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import os as _os
        tmp = Path(tempfile.mkdtemp(prefix="wc_pres_"))
        target = tmp / "jobs.json"
        target.write_text("{}", encoding="utf-8")
        before = target.stat() if fx.get("has_before") else None
        self._fn(target, before)
        return "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
