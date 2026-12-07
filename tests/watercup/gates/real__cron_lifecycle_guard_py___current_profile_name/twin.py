"""twin for cron/lifecycle_guard.py:_current_profile_name."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "cron/lifecycle_guard.py"
    PY_FN = "_current_profile_name"
    C_FN = "_current_profile_name"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_cli.profiles")
        stub.current_profile_name = lambda: "work"
        saved = sys.modules.get("hermes_cli.profiles")
        try:
            sys.modules["hermes_cli.profiles"] = stub
            r = self._fn()
            return str(r) if r else "None"
        finally:
            if saved is None:
                sys.modules.pop("hermes_cli.profiles", None)
            else:
                sys.modules["hermes_cli.profiles"] = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
