"""twin for tools/skills_hub.py:ensure_hub_dirs."""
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
    PY_MODULE = "tools/skills_hub.py"
    PY_FN = "ensure_hub_dirs"
    C_FN = "ensure_hub_dirs"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-hubdirs-"))
            hub = d / ".hub"
            quar = hub / "quarantine"
            cache = hub / "index-cache"
            lock = hub / "lock.json"
            audit = hub / "audit.log"
            taps = hub / "taps.json"
            origs = {k: getattr(mod, k) for k in ("_hub_dir", "_quarantine_dir", "_index_cache_dir", "_lock_file", "_audit_log", "_taps_file")}
            try:
                mod._hub_dir = lambda: hub
                mod._quarantine_dir = lambda: quar
                mod._index_cache_dir = lambda: cache
                mod._lock_file = lambda: lock
                mod._audit_log = lambda: audit
                mod._taps_file = lambda: taps
                mod.ensure_hub_dirs()
                return "%s:%s:%s:%s:%s" % (hub.is_dir(), quar.is_dir(), json.loads(lock.read_text(encoding="utf-8"))["version"], json.loads(taps.read_text(encoding="utf-8"))["taps"] == [], audit.exists())
            finally:
                for _k, _v in origs.items():
                    setattr(mod, _k, _v)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
