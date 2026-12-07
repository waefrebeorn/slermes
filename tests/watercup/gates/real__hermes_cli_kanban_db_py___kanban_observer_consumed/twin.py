"""twin for hermes_cli/kanban_db.py:_kanban_observer_consumed."""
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
    PY_FN = "_kanban_observer_consumed"
    C_FN = "_kanban_observer_consumed"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_cli.lifecycle")
        stub.has_hook = lambda event: bool(fx.get("has_hook"))
        saved_lc = sys.modules.get("hermes_cli.lifecycle")
        try:
            sys.modules["hermes_cli.lifecycle"] = stub
            return str(self._fn(fx.get("event") or "on_kanban_task_updated"))
        finally:
            if saved_lc is None:
                sys.modules.pop("hermes_cli.lifecycle", None)
            else:
                sys.modules["hermes_cli.lifecycle"] = saved_lc

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
