"""twin for agent/curator.py:_write_run_report."""
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/curator.py"
    PY_FN = "_write_run_report"
    C_FN = "_write_run_report"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        _td = tempfile.mkdtemp()
        mod = self._mod
        saved = getattr(mod, "_reports_root", None)
        try:
            if saved is not None:
                mod._reports_root = lambda: Path(_td)
            try:
                r = self._fn(started_at=datetime(2026, 1, 1, tzinfo=timezone.utc), elapsed_seconds=0, auto_counts={}, auto_summary="", before_report=[], before_names=set(), after_report=[], llm_meta={})
                return "None" if r is None else Path(str(r)).name
            except Exception as exc:
                return "exc:%s" % type(exc).__name__
        finally:
            if saved is not None:
                mod._reports_root = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
