"""twin for hermes_cli/plugins_cmd.py:_save_enabled_set."""
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/plugins_cmd.py"
    PY_FN = "_save_enabled_set"
    C_FN = "_save_enabled_set"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_cli._old_updater")
        stub.stop_historical_updater = lambda where: None
        saved = sys.modules.get("hermes_cli._old_updater")
        try:
            sys.modules["hermes_cli._old_updater"] = stub
            r = self._fn(set())
            return "stopped" if r is None else "value"
        finally:
            if saved is None:
                sys.modules.pop("hermes_cli._old_updater", None)
            else:
                sys.modules["hermes_cli._old_updater"] = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
