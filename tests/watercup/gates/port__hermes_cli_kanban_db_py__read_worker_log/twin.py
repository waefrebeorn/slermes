"""twin for hermes_cli/kanban_db.py:read_worker_log."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_db.py"
    PY_FN = "read_worker_log"
    C_FN = "read_worker_log"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile as _tf
        td = Path(_tf.mkdtemp())
        logp = td / "w.log"
        if not fx.get("missing"):
            logp.write_text(fx.get("content") or "", encoding="utf-8")
        saved = mod.worker_log_path
        try:
            mod.worker_log_path = lambda task_id, board=None: logp
            r = self._fn(fx.get("task_id") or "t1")
            return "None" if r is None else r
        finally:
            mod.worker_log_path = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
