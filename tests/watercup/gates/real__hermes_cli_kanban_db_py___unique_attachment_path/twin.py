"""twin for hermes_cli/kanban_db.py:_unique_attachment_path."""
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
    PY_FN = "_unique_attachment_path"
    C_FN = "_unique_attachment_path"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import tempfile as _tf
        td = Path(_tf.mkdtemp())
        if fx.get("used_name"):
            used = {td / fx.get("used_name")}
        else:
            used = set()
        r = self._fn(td, fx.get("filename") or "name.txt", used)
        return r.name

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
