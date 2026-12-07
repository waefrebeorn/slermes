"""twin for hermes_cli/goals.py:gather_background_processes."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/goals.py"
    PY_FN = "gather_background_processes"
    C_FN = "gather_background_processes"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("tools.process_registry")
        stub.process_registry = types.SimpleNamespace(list_sessions=lambda task_id=None: [])
        saved_pr = sys.modules.get("tools.process_registry")
        try:
            sys.modules["tools.process_registry"] = stub
            r = self._fn(fx.get("task_id"))
            return "count:%d" % len(r) if isinstance(r, list) else str(r)
        finally:
            if saved_pr is None:
                sys.modules.pop("tools.process_registry", None)
            else:
                sys.modules["tools.process_registry"] = saved_pr

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
