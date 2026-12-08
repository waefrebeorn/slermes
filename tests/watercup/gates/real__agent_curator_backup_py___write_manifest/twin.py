"""twin for agent/curator_backup.py:_write_manifest."""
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
    PY_FN = "_write_manifest"
    C_FN = "_write_manifest"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-wmanifest-"))
            dest = d / "snap"
            dest.mkdir(parents=True)
            archive = dest / "skills.tar.gz"
            archive.write_bytes(b"1234567")
            mod._write_manifest(dest, "manual", archive, 3, {"backed_up": True, "jobs_count": 2})
            mf = json.loads((dest / "manifest.json").read_text(encoding="utf-8"))
            return "%s:%s:%s:%s:%s" % (mf.get("reason"), mf.get("archive_bytes"), mf.get("skill_files"), mf.get("cron_jobs", {}).get("backed_up"), mf.get("cron_jobs", {}).get("jobs_count"))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
