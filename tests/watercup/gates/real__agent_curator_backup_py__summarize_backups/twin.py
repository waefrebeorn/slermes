"""twin for agent/curator_backup.py:summarize_backups."""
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
    PY_FN = "summarize_backups"
    C_FN = "summarize_backups"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-summ-"))
            backups = d / ".curator_backups"
            s1 = backups / "2026-01-01T00-00-00Z"
            s1.mkdir(parents=True)
            (s1 / "skills.tar.gz").write_bytes(b"12345")
            (s1 / "manifest.json").write_text(json.dumps({"reason": "manual", "skill_files": 3}), encoding="utf-8")
            s2 = backups / "2026-01-02T00-00-00Z"
            s2.mkdir(parents=True)
            (s2 / "skills.tar.gz").write_bytes(b"123")
            (s2 / "manifest.json").write_text(json.dumps({"reason": "pre-rollback", "skill_files": 1}), encoding="utf-8")
            orig = mod._backups_dir
            try:
                mod._backups_dir = lambda: backups
                out = mod.summarize_backups()
                lines = out.split(chr(10))
                return "%d:%s:%d" % (len(lines), "manual" in out, out.split(chr(10))[0].startswith("id"))
            finally:
                mod._backups_dir = orig
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
