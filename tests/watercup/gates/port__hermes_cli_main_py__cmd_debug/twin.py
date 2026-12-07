"""twin for hermes_cli/main.py:cmd_debug."""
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
    PY_FN = "cmd_debug"
    C_FN = "cmd_debug"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_cli.debug")
        calls = []
        def _fn(args):
            calls.append(getattr(args, "tag", None))
            return fx.get("rc")
        stub.run_debug = _fn
        saved_d = sys.modules.get("hermes_cli.debug")
        try:
            sys.modules["hermes_cli.debug"] = stub
            r = self._fn(types.SimpleNamespace(tag=fx.get("tag")))
            return "called:%s|%s" % (calls[0] if calls else "", r)
        finally:
            if saved_d is None:
                sys.modules.pop("hermes_cli.debug", None)
            else:
                sys.modules["hermes_cli.debug"] = saved_d

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
