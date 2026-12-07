"""twin for hermes_cli/main.py:cmd_logs."""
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
    PY_FN = "cmd_logs"
    C_FN = "mn_cmd_logs"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_cli.logs")
        calls = []
        stub.list_logs = lambda: calls.append("list")
        stub.tail_log = lambda *a, **kw: calls.append("tail")
        saved_l = sys.modules.get("hermes_cli.logs")
        try:
            sys.modules["hermes_cli.logs"] = stub
            args = types.SimpleNamespace(log_name=fx.get("log_name"))
            self._fn(args)
            if calls and calls[0] == "list":
                return "list"
            return "tail:%s" % (fx.get("log_name") or "agent")
        finally:
            if saved_l is None:
                sys.modules.pop("hermes_cli.logs", None)
            else:
                sys.modules["hermes_cli.logs"] = saved_l

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
