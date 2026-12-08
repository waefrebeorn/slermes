"""twin for agent/curator_backup.py:_resolve_backup."""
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
    PY_FN = "_resolve_backup"
    C_FN = "_resolve_backup"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-resolve-"))
            backups = d / ".curator_backups"
            snap = backups / "2026-05-01T13-05-42Z"
            snap.mkdir(parents=True)
            (snap / "skills.tar.gz").write_bytes(b"x")
            notar = backups / "2026-05-02T13-05-42Z"
            notar.mkdir(parents=True)
            orig = mod._backups_dir
            try:
                mod._backups_dir = lambda: backups
                a = mod._resolve_backup("2026-05-01T13-05-42Z")
                b = mod._resolve_backup(None)
                c = mod._resolve_backup("nope")
                e = mod._resolve_backup("2026-05-02T13-05-42Z")
                return "%s|%s|%s|%s" % (a.name if a else "-", b.name if b else "-", c, e)
            finally:
                mod._backups_dir = orig
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
