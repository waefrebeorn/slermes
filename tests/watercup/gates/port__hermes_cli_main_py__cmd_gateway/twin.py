"""twin for hermes_cli/main.py:cmd_gateway."""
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
    PY_FN = "cmd_gateway"
    C_FN = "mn_cmd_gateway"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_cli.gateway")
        calls = []
        stub.gateway_command = lambda args: calls.append(getattr(args, "gateway_command", None))
        saved_g = sys.modules.get("hermes_cli.gateway")
        try:
            sys.modules["hermes_cli.gateway"] = stub
            args = types.SimpleNamespace(gateway_command=fx.get("gateway_command"))
            self._fn(args)
            return "called:%s" % (calls[0] if calls else "")
        finally:
            if saved_g is None:
                sys.modules.pop("hermes_cli.gateway", None)
            else:
                sys.modules["hermes_cli.gateway"] = saved_g

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
