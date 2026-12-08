"""twin for tools/environments/vercel_sandbox.py:_delete_snapshot."""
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
import types
from datetime import datetime, timedelta, timezone, UTC
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/environments/vercel_sandbox.py"
    PY_FN = "_delete_snapshot"
    C_FN = "_delete_snapshot"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-snap-"))
            store_path = d / "snaps.json"
            mod._snapshot_store = lambda: store_path
            store_path.write_text(json.dumps({"t1": "snap-1", "t2": "snap-2"}), encoding="utf-8")
            mod._delete_snapshot("t1", "snap-1")
            mid = json.loads(store_path.read_text(encoding="utf-8"))
            mod._delete_snapshot("t2", "wrong")
            fin = json.loads(store_path.read_text(encoding="utf-8"))
            return "%s:%s:%d" % (",".join(sorted(mid.keys())), ",".join(sorted(fin.keys())), len(fin))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
