"""twin for tools/skills_hub.py:_read_index_cache."""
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
    PY_FN = "_read_index_cache"
    C_FN = "_read_index_cache"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-idxcache-"))
            orig = mod._index_cache_dir
            try:
                mod._index_cache_dir = lambda: d
                (d / "fresh.json").write_text(json.dumps({"a": 1}), encoding="utf-8")
                stale = d / "stale.json"
                stale.write_text(json.dumps({"a": 2}), encoding="utf-8")
                old = time.time() - 100000
                os.utime(stale, (old, old))
                data = mod._read_index_cache("fresh")
                miss = mod._read_index_cache("stale")
                return "%s:%s" % (data.get("a") if data else "-", miss is None)
            finally:
                mod._index_cache_dir = orig
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
