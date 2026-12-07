"""twin for hermes_cli/kanban_db.py:_safe_attachment_name."""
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
    PY_FN = "_safe_attachment_name"
    C_FN = "_safe_attachment_name"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            return str(self._fn(fx.get("raw") or ""))
        except ValueError:
            return "raise:ValueError"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
