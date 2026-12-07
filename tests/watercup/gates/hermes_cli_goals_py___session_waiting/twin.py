"""twin for hermes_cli/goals.py:_session_waiting."""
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
    PY_FN = "_session_waiting"
    C_FN = "_session_waiting"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("tools.process_registry")
        stub.process_registry = types.SimpleNamespace(is_session_waiting=lambda sid: True)
        saved_pr = sys.modules.get("tools.process_registry")
        try:
            sys.modules["tools.process_registry"] = stub
            return str(self._fn(fx.get("session_id") or "s1"))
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
