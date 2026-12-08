"""twin for agent/curator_backup.py:_backup_cron_jobs_into."""
import io
import json
import logging
import os
import queue
import re
import sqlite3
import sys
import tempfile
import threading
import time
import types
from datetime import datetime, timedelta, timezone, UTC
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/curator_backup.py"
    PY_FN = "_backup_cron_jobs_into"
    C_FN = "_backup_cron_jobs_into"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            import hermes_constants as _hc
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-cronbk-"))
            home = d / "home"
            home.mkdir(parents=True)
            dest = d / "dest"
            dest.mkdir(parents=True)
            orig = _hc.get_hermes_home
            try:
                _hc.get_hermes_home = lambda: home
                a = mod._backup_cron_jobs_into(dest)
                (home / "cron").mkdir(parents=True)
                (home / "cron" / "jobs.json").write_text(json.dumps({"jobs": [{"id": "j1"}, {"id": "j2"}], "updated_at": "x"}), encoding="utf-8")
                b = mod._backup_cron_jobs_into(dest)
                copied = (dest / "cron-jobs.json").exists()
                return "%s:%s:%s:%s" % (a.get("backed_up"), a.get("reason"), b.get("backed_up"), copied)
            finally:
                _hc.get_hermes_home = orig
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
