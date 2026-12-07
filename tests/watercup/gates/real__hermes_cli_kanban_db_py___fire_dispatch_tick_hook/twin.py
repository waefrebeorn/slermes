"""twin for hermes_cli/kanban_db.py:_fire_dispatch_tick_hook."""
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
    PY_FN = "_fire_dispatch_tick_hook"
    C_FN = "_fire_dispatch_tick_hook"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_consumed = mod._kanban_observer_consumed
        try:
            mod._kanban_observer_consumed = lambda event: False
            mod._fire_dispatch_tick_hook(types.SimpleNamespace())
            return "skipped"
        finally:
            mod._kanban_observer_consumed = saved_consumed

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
