"""twin for tools/environments/vercel_sandbox.py:_snapshot_sandbox."""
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
    PY_FN = "_snapshot_sandbox"
    C_FN = "_snapshot_sandbox"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            Env = vars(mod).get("VercelSandboxEnvironment")
            obj = object.__new__(Env)
            obj._persistent = True
            obj._task_id = "t1"
            d = Path(tempfile.mkdtemp(prefix="ve-snapobj-"))
            store = d / "snaps.json"
            mod._snapshot_store = lambda: store
            class _SB:
                def __init__(self):
                    self.calls = 0
                def snapshot(self):
                    self.calls += 1
                    return {"snapshot_id": "snap-7"}
            sb = _SB()
            obj._snapshot_sandbox(sb)
            data = json.loads(store.read_text(encoding="utf-8"))
            obj._persistent = False
            sb2 = _SB()
            obj._snapshot_sandbox(sb2)
            return "%s:%d:%d" % (data.get("t1"), sb.calls, sb2.calls)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
