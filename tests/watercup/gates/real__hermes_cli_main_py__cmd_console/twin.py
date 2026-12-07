"""twin for hermes_cli/main.py:cmd_console."""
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
    PY_FN = "cmd_console"
    C_FN = "cmd_console"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_cli.console_engine")
        stub.run_console_repl = lambda: fx.get("rc")
        saved_c = sys.modules.get("hermes_cli.console_engine")
        try:
            sys.modules["hermes_cli.console_engine"] = stub
            r = self._fn(types.SimpleNamespace(tag="a"))
            return str(r)
        finally:
            if saved_c is None:
                sys.modules.pop("hermes_cli.console_engine", None)
            else:
                sys.modules["hermes_cli.console_engine"] = saved_c

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
