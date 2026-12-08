"""twin for agent/curator_backup.py:list_backups."""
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
    PY_FN = "list_backups"
    C_FN = "list_backups"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-listb-"))
            backups = d / ".curator_backups"
            s1 = backups / "2026-01-01T00-00-00Z"
            s1.mkdir(parents=True)
            (s1 / "skills.tar.gz").write_bytes(b"12345")
            (s1 / "manifest.json").write_text(json.dumps({"reason": "manual", "skill_files": 3}), encoding="utf-8")
            s2 = backups / "2026-01-02T00-00-00Z"
            s2.mkdir(parents=True)
            (s2 / "skills.tar.gz").write_bytes(b"123")
            orig = mod._backups_dir
            try:
                mod._backups_dir = lambda: backups
                rows = mod.list_backups()
                return "%s:%s:%s" % (",".join(r["id"] for r in rows), rows[0].get("archive_bytes") if rows else "-", rows[1].get("reason") if len(rows) > 1 else "-")
            finally:
                mod._backups_dir = orig
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
