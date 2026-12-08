"""twin for agent/curator_backup.py:_read_manifest."""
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
    PY_FN = "_read_manifest"
    C_FN = "_read_manifest"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-manifest-"))
            (d / "manifest.json").write_text(json.dumps({"id": "x", "reason": "manual"}), encoding="utf-8")
            a = mod._read_manifest(d)
            b = mod._read_manifest(d / "nope")
            (d / "manifest.json").write_text("{bad json", encoding="utf-8")
            c = mod._read_manifest(d)
            return "%s:%s:%s:%s" % (a.get("id"), a.get("reason"), b == {}, c == {})
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
