"""twin for hermes_cli/main.py:cmd_verify."""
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
    PY_FN = "cmd_verify"
    C_FN = "cmd_verify"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_cli.verify_cmd")
        stub.run_verify_command = lambda args: fx.get("rc")
        saved_v = sys.modules.get("hermes_cli.verify_cmd")
        try:
            sys.modules["hermes_cli.verify_cmd"] = stub
            try:
                self._fn(types.SimpleNamespace(tag="a"))
                return "returned"
            except SystemExit as e:
                return "exit:%s" % e.code
        finally:
            if saved_v is None:
                sys.modules.pop("hermes_cli.verify_cmd", None)
            else:
                sys.modules["hermes_cli.verify_cmd"] = saved_v

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
