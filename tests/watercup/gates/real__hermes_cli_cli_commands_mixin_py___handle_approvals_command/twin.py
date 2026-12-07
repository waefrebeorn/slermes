"""twin for hermes_cli/cli_commands_mixin.py:_handle_approvals_command."""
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
    PY_FN = "_handle_approvals_command"
    C_FN = "_handle_approvals_command"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_handle_approvals_command" in vars(_v):
                owner_cls = _v
                break
        stub = types.ModuleType("hermes_cli.approval_mode")
        calls = []
        stub.run_approval_mode_command = lambda *a, **kw: calls.append(a) or types.SimpleNamespace(message="ok")
        saved_am = sys.modules.get("hermes_cli.approval_mode")
        obj = object.__new__(owner_cls)
        try:
            sys.modules["hermes_cli.approval_mode"] = stub
            obj._handle_approvals_command(fx.get("cmd_original") or "/approvals")
            return "called" if calls else "silent"
        finally:
            if saved_am is None:
                sys.modules.pop("hermes_cli.approval_mode", None)
            else:
                sys.modules["hermes_cli.approval_mode"] = saved_am

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
