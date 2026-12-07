"""twin for hermes_cli/cli_commands_mixin.py:_handle_curator_command."""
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
    PY_FN = "_handle_curator_command"
    C_FN = "_handle_curator_command"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_handle_curator_command" in vars(_v):
                owner_cls = _v
                break
        stub = types.ModuleType("hermes_cli.curator")
        calls = []
        stub.cli_main = lambda tokens: calls.append(list(tokens))
        saved_cur = sys.modules.get("hermes_cli.curator")
        obj = object.__new__(owner_cls)
        try:
            sys.modules["hermes_cli.curator"] = stub
            obj._handle_curator_command(fx.get("cmd") or "/curator status")
            return ",".join(str(x) for x in calls[0]) if calls else "none"
        finally:
            if saved_cur is None:
                sys.modules.pop("hermes_cli.curator", None)
            else:
                sys.modules["hermes_cli.curator"] = saved_cur

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
