"""twin for hermes_cli/main.py:_run_with_idle_timeout."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/main.py"
    PY_FN = "_run_with_idle_timeout"
    C_FN = "_run_with_idle_timeout"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_cli._old_updater")
        calls = []
        stub.stop_historical_updater = lambda caller: calls.append(caller)
        saved_o = sys.modules.get("hermes_cli._old_updater")
        try:
            sys.modules["hermes_cli._old_updater"] = stub
            r = self._fn(["npm", "run", "build"], Path("/proj"))
            return "stopped:%s" % (calls[0] if calls else "")
        finally:
            if saved_o is None:
                sys.modules.pop("hermes_cli._old_updater", None)
            else:
                sys.modules["hermes_cli._old_updater"] = saved_o

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
