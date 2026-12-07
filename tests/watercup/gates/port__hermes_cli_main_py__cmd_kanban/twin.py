"""twin for hermes_cli/main.py:cmd_kanban."""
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
    PY_FN = "cmd_kanban"
    C_FN = "cmd_kanban"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_cli.kanban")
        calls = []
        def _fn(args):
            calls.append(getattr(args, "tag", None))
            return fx.get("rc")
        stub.kanban_command = _fn
        saved_k = sys.modules.get("hermes_cli.kanban")
        try:
            sys.modules["hermes_cli.kanban"] = stub
            r = self._fn(types.SimpleNamespace(tag=fx.get("tag")))
            return "called:%s|%s" % (calls[0] if calls else "", r)
        finally:
            if saved_k is None:
                sys.modules.pop("hermes_cli.kanban", None)
            else:
                sys.modules["hermes_cli.kanban"] = saved_k

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
