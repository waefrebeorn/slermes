"""twin for hermes_cli/main.py:cmd_hooks."""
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
    PY_FN = "cmd_hooks"
    C_FN = "cmd_hooks"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_cli.hooks")
        calls = []
        def _fn(args):
            calls.append(getattr(args, "tag", None))
            return fx.get("rc")
        stub.hooks_command = _fn
        saved_m = sys.modules.get("hermes_cli.hooks")
        try:
            sys.modules["hermes_cli.hooks"] = stub
            r = self._fn(types.SimpleNamespace(tag=fx.get("tag")))
            return "called:%s|%s" % (calls[0] if calls else "", r)
        finally:
            if saved_m is None:
                sys.modules.pop("hermes_cli.hooks", None)
            else:
                sys.modules["hermes_cli.hooks"] = saved_m

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
