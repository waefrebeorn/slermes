"""twin for cron/scheduler_provider.py:_existing_profile_homes."""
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
    PY_MODULE = "cron/scheduler_provider.py"
    PY_FN = "_existing_profile_homes"
    C_FN = "_existing_profile_homes"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-homes-"))
            exists_dir = d / "exists"
            exists_dir.mkdir(parents=True)
            missing = d / "missing"
            a = mod._existing_profile_homes([("p1", exists_dir), ("p2", missing), exists_dir])
            def _boom():
                raise RuntimeError("enum down")
            b = mod._existing_profile_homes(_boom)
            c = mod._existing_profile_homes(lambda: [("p3", exists_dir)])
            return "%d:%s:%d:%d" % (len(a), a[0][0] if a and isinstance(a[0], tuple) else "-", len(b), len(c))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
