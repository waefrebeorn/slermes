"""twin for hermes_cli/main.py:cmd_proxy."""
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
    PY_FN = "cmd_proxy"
    C_FN = "cmd_proxy"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_cli.proxy.cli")
        stub.cmd_proxy = lambda args: fx.get("rc")
        saved_p = sys.modules.get("hermes_cli.proxy.cli")
        args = types.SimpleNamespace(tag="a")
        try:
            sys.modules["hermes_cli.proxy.cli"] = stub
            try:
                r = self._fn(args)
                return "exit:%s" % r.code if isinstance(r, SystemExit) else "ok"
            except SystemExit as e:
                return "exit:%s" % e.code
        finally:
            if saved_p is None:
                sys.modules.pop("hermes_cli.proxy.cli", None)
            else:
                sys.modules["hermes_cli.proxy.cli"] = saved_p

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
