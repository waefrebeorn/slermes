"""twin for hermes_cli/kanban_db.py:scoped_current_board."""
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
    PY_FN = "scoped_current_board"
    C_FN = "scoped_current_board"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        with mod.scoped_current_board(fx.get("slug") or "b1"):
            inside = mod._CURRENT_BOARD_OVERRIDE.get()
        after = mod._CURRENT_BOARD_OVERRIDE.get()
        return "%s|%s" % (inside, after)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
