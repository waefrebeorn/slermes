"""twin for tools/kanban_tools.py:_task_summary_dict."""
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
    PY_MODULE = "tools/kanban_tools.py"
    PY_FN = "_task_summary_dict"
    C_FN = "_task_summary_dict"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        kb = types.SimpleNamespace(parent_ids=lambda conn, tid: [], child_ids=lambda conn, tid: [])
        task = types.SimpleNamespace(id="t1")
        try:
            r = self._fn(kb, None, task)
            return json.dumps({"pc": r.get("parent_count"), "cc": r.get("child_count")}, sort_keys=True) if isinstance(r, dict) else str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
