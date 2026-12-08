"""twin for tools/environments/vercel_sandbox.py:_extract_snapshot_id."""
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
    PY_FN = "_extract_snapshot_id"
    C_FN = "_extract_snapshot_id"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod._extract_snapshot_id
            return "%s|%s|%s|%s" % (f({"snapshotId": "snap-1"}), f(types.SimpleNamespace(id="snap-2")), f({}), f({"snapshot_id": ""}))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
