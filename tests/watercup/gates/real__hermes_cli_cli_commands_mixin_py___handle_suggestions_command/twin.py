"""twin for hermes_cli/cli_commands_mixin.py:_handle_suggestions_command."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/cli_commands_mixin.py"
    PY_FN = "_handle_suggestions_command"
    C_FN = "_handle_suggestions_command"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_handle_suggestions_command" in vars(_v):
                owner_cls = _v
                break
        stub = types.ModuleType("hermes_cli.suggestions_cmd")
        calls = []
        stub.handle_suggestions_command = lambda args: calls.append(args) or "sugg-out"
        saved_sugg = sys.modules.get("hermes_cli.suggestions_cmd")
        printed = []
        obj = object.__new__(owner_cls)
        obj._console_print = lambda *a, **kw: printed.append(a)
        try:
            sys.modules["hermes_cli.suggestions_cmd"] = stub
            obj._handle_suggestions_command(fx.get("cmd") or "/suggestions")
            return "printed" if printed and "sugg-out" in str(printed[0]) else "other"
        finally:
            if saved_sugg is None:
                sys.modules.pop("hermes_cli.suggestions_cmd", None)
            else:
                sys.modules["hermes_cli.suggestions_cmd"] = saved_sugg

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
