"""twin for hermes_cli/gateway.py:_gateway_command_inner."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway.py"
    PY_FN = "_gateway_command_inner"
    C_FN = "_gateway_command_inner"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._GATEWAY_SUBCOMMANDS
        calls = []
        try:
            mod._GATEWAY_SUBCOMMANDS = {fx.get("gateway_command"): (lambda a: calls.append(a.gateway_command))} if fx.get("known") else {}
            args = types.SimpleNamespace(gateway_command=fx.get("gateway_command"))
            self._fn(args)
            return "called:%s" % calls[0] if calls else "none"
        finally:
            mod._GATEWAY_SUBCOMMANDS = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
