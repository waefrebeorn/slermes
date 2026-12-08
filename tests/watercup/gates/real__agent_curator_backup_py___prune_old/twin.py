"""twin for agent/curator_backup.py:_prune_old."""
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
    PY_FN = "_prune_old"
    C_FN = "_prune_old"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-prune-"))
            backups = d / ".curator_backups"
            backups.mkdir(parents=True)
            for name in ("2026-01-01T00-00-00Z", "2026-01-02T00-00-00Z", "2026-01-03T00-00-00Z", "2026-01-04T00-00-00Z", ".rollback-staging-old", ".rollback-unrestored-keep", "random-dir"):
                (backups / name).mkdir(parents=True)
            orig = mod._backups_dir
            try:
                mod._backups_dir = lambda: backups
                deleted = mod._prune_old(2, protect={"2026-01-01T00-00-00Z"})
                return "%s:%s:%s:%s" % (deleted, (backups / "2026-01-01T00-00-00Z").exists(), (backups / ".rollback-staging-old").exists(), (backups / ".rollback-unrestored-keep").exists())
            finally:
                mod._backups_dir = orig
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
