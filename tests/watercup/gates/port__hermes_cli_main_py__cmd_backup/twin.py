"""twin for hermes_cli/main.py:cmd_backup."""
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
    PY_FN = "cmd_backup"
    C_FN = "mn_cmd_backup"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_cli.backup")
        calls = []
        stub.run_quick_backup = lambda args: calls.append("quick")
        stub.run_backup = lambda args: bool(fx.get("backup_ok"))
        saved_b = sys.modules.get("hermes_cli.backup")
        try:
            sys.modules["hermes_cli.backup"] = stub
            args = types.SimpleNamespace(quick=bool(fx.get("quick")))
            try:
                self._fn(args)
                return "quick" if calls else "ran"
            except SystemExit as e:
                return "exit:%s" % e.code
        finally:
            if saved_b is None:
                sys.modules.pop("hermes_cli.backup", None)
            else:
                sys.modules["hermes_cli.backup"] = saved_b

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
