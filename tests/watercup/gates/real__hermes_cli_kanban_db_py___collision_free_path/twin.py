"""twin for hermes_cli/kanban_db.py:_collision_free_path."""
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
    PY_FN = "_collision_free_path"
    C_FN = "_collision_free_path"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import tempfile as _tf
        td = Path(_tf.mkdtemp())
        for name in (fx.get("existing") or []):
            (td / name).write_text("x")
        r = self._fn(td, fx.get("safe_name") or "foo.pdf")
        return r.name

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
