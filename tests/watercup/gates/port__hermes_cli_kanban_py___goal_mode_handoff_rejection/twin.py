"""twin for hermes_cli/kanban.py:_goal_mode_handoff_rejection."""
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
    PY_FN = "_goal_mode_handoff_rejection"
    C_FN = "_goal_mode_handoff_rejection"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(fx.get("task"), fx.get("evidence") or "ev")
        return "|".join(str(x) for x in r) if isinstance(r, tuple) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
