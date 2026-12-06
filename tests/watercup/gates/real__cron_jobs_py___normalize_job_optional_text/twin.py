"""twin for cron/jobs_normalize.py:_normalize_job_optional_text."""
import json
import tempfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs_normalize.py"
    PY_FN = "_normalize_job_optional_text"
    C_FN = "cronjobs_normalize_job_optional_text_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(fx.get("v"), strip_trailing_slash=bool(fx.get("strip")))
        return "none" if r is None else r

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
