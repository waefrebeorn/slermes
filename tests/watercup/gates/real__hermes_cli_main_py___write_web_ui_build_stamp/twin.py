"""twin for hermes_cli/main.py:_write_web_ui_build_stamp."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/main_web_build.py"
    PY_FN = "_write_web_ui_build_stamp"
    C_FN = "_write_web_ui_build_stamp"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        stub = types.ModuleType("hermes_cli._old_updater")
        calls = []
        stub.stop_historical_updater = lambda caller: calls.append(caller)
        saved_o = sys.modules.get("hermes_cli._old_updater")
        try:
            sys.modules["hermes_cli._old_updater"] = stub
            self._fn(Path("/proj"), Path("/proj/web"))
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
