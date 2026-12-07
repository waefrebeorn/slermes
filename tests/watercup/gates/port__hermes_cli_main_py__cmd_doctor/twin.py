"""twin for hermes_cli/main.py:cmd_doctor."""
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
    PY_FN = "cmd_doctor"
    C_FN = "mn_cmd_doctor"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_cli.doctor")
        calls = []
        def _fn(args):
            calls.append(getattr(args, "tag", None))
            return fx.get("rc")
        stub.run_doctor = _fn
        saved_m = sys.modules.get("hermes_cli.doctor")
        try:
            sys.modules["hermes_cli.doctor"] = stub
            r = self._fn(types.SimpleNamespace(tag=fx.get("tag")))
            return "called:%s|%s" % (calls[0] if calls else "", r)
        finally:
            if saved_m is None:
                sys.modules.pop("hermes_cli.doctor", None)
            else:
                sys.modules["hermes_cli.doctor"] = saved_m

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
