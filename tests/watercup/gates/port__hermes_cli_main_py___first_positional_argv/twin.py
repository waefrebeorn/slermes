"""twin for hermes_cli/main.py:_first_positional_argv."""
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
    PY_FN = "_first_positional_argv"
    C_FN = "_first_positional_argv"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_cli._parser")
        stub.command_argv = lambda argv: list(fx.get("command_argv") or [])
        saved = sys.modules.get("hermes_cli._parser")
        saved_argv = sys.argv
        try:
            sys.modules["hermes_cli._parser"] = stub
            sys.argv = ["hermes"] + list(fx.get("argv") or [])
            r = self._fn()
            return r if r else "none"
        finally:
            if saved is None:
                sys.modules.pop("hermes_cli._parser", None)
            else:
                sys.modules["hermes_cli._parser"] = saved
            sys.argv = saved_argv

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
