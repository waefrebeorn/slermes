"""twin for hermes_cli/main.py:cmd_project."""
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
    PY_FN = "cmd_project"
    C_FN = "cmd_project"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_cli.projects_cmd")
        calls = []
        def _fn(args):
            calls.append(getattr(args, "tag", None))
            return fx.get("rc")
        stub.projects_command = _fn
        saved_p = sys.modules.get("hermes_cli.projects_cmd")
        try:
            sys.modules["hermes_cli.projects_cmd"] = stub
            r = self._fn(types.SimpleNamespace(tag=fx.get("tag")))
            return "called:%s|%s" % (calls[0] if calls else "", r)
        finally:
            if saved_p is None:
                sys.modules.pop("hermes_cli.projects_cmd", None)
            else:
                sys.modules["hermes_cli.projects_cmd"] = saved_p

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
