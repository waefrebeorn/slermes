"""twin for agent/curator_backup.py:_restore_cron_skill_links."""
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
    PY_FN = "_restore_cron_skill_links"
    C_FN = "_restore_cron_skill_links"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            import contextlib as _ctxmod
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-cronlink-"))
            snap = d / "snap"
            snap.mkdir(parents=True)
            (snap / "cron-jobs.json").write_text(json.dumps({"jobs": [{"id": "j1", "skills": ["a"], "skill": "old"}, {"id": "j2", "skills": ["x"]}]}), encoding="utf-8")
            live = [{"id": "j1", "skills": ["b"], "skill": "old"}, {"id": "j3", "skills": ["live"]}]
            saved = sys.modules.get("cron.jobs")
            fake = types.ModuleType("cron.jobs")
            fake._jobs_lock = lambda: _ctxmod.nullcontext()
            fake.load_jobs = lambda: live
            saved_jobs = []
            fake.save_jobs = lambda jobs: saved_jobs.append([dict(j) for j in jobs])
            try:
                sys.modules["cron.jobs"] = fake
                report = mod._restore_cron_skill_links(snap)
                j1 = next((j for j in saved_jobs[0] if j.get("id") == "j1"), {}) if saved_jobs else {}
                return "%s:%s:%s:%s" % (report.get("attempted"), [r["job_id"] for r in report.get("restored", [])], [s["job_id"] for s in report.get("skipped_missing", [])], j1.get("skills"))
            finally:
                if saved is None:
                    sys.modules.pop("cron.jobs", None)
                else:
                    sys.modules["cron.jobs"] = saved
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
