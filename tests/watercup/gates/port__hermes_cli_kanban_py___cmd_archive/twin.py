"""twin for hermes_cli/kanban.py:_cmd_archive."""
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
    PY_FN = "_cmd_archive"
    C_FN = "_cmd_archive"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        args = types.SimpleNamespace(task_ids=fx.get("task_ids") or [], purge_ids=fx.get("purge_ids") or [])
        return str(self._fn(args))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
