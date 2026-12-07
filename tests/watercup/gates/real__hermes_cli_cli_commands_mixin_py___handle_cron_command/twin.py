"""twin for hermes_cli/cli_commands_mixin.py:_handle_cron_command."""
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
    PY_FN = "_handle_cron_command"
    C_FN = "_handle_cron_command"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_handle_cron_command" in vars(_v):
                owner_cls = _v
                break
        mod = self._mod
        stub = types.ModuleType("hermes_cli.cli_cron_lines")
        stub.cron_command_lines = lambda arg: ["line1", "line2"]
        saved_cl = sys.modules.get("hermes_cli.cli_cron_lines")
        calls = []
        saved_pr = getattr(mod, "_pr", None)
        obj = object.__new__(owner_cls)
        try:
            sys.modules["hermes_cli.cli_cron_lines"] = stub
            if saved_pr is not None:
                mod._pr = lambda *a, **kw: calls.append(a)
            obj._handle_cron_command(fx.get("cmd") or "/cron list")
            return "printed" if calls and calls[0] == ("line1", "line2") else "other"
        finally:
            if saved_cl is None:
                sys.modules.pop("hermes_cli.cli_cron_lines", None)
            else:
                sys.modules["hermes_cli.cli_cron_lines"] = saved_cl
            if saved_pr is not None:
                mod._pr = saved_pr

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
