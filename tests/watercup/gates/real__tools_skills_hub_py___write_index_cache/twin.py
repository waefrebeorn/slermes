"""twin for tools/skills_hub.py:_write_index_cache."""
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
    PY_FN = "_write_index_cache"
    C_FN = "_write_index_cache"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-wcache-"))
            hub = d / "hub"
            cache = d / "cache"
            orig_idx = mod._index_cache_dir
            orig_hub = mod._hub_dir
            try:
                mod._index_cache_dir = lambda: cache
                mod._hub_dir = lambda: hub
                hub.mkdir(parents=True, exist_ok=True)
                mod._write_index_cache("k1", {"x": 2})
                data = json.loads((cache / "k1.json").read_text(encoding="utf-8"))
                return "%s:%s" % (data.get("x"), (hub / ".ignore").exists())
            finally:
                mod._index_cache_dir = orig_idx
                mod._hub_dir = orig_hub
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
