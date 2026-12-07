"""twin for hermes_cli/kanban.py:_cmd_attach."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban.py"
    PY_FN = "_cmd_attach"
    C_FN = "_cmd_attach"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_wr = getattr(mod, "_worker_run_id_for", None)
        args = types.SimpleNamespace(task_id="t1", path=fx.get("path") or "/nonexistent/nope.txt", name=None, content_type=None, author=None)
        try:
            if saved_wr is not None:
                mod._worker_run_id_for = lambda tid: None
            return str(self._fn(args))
        finally:
            if saved_wr is not None:
                mod._worker_run_id_for = saved_wr

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
