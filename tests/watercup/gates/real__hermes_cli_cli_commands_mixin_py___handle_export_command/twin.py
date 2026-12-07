"""twin for hermes_cli/cli_commands_mixin.py:_handle_export_command."""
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
    PY_FN = "_handle_export_command"
    C_FN = "_handle_export_command"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_handle_export_command" in vars(_v):
                owner_cls = _v
                break
        mod = self._mod
        stub = types.ModuleType("hermes_cli.profiles")
        stub.export_profile = lambda name, out: "/tmp/out.tar.gz"
        stub.get_active_profile_name = lambda: "default"
        stub.get_profile_export_path = lambda name: "/tmp/out.tar.gz"
        saved_prof = sys.modules.get("hermes_cli.profiles")
        calls = []
        saved_pr = getattr(mod, "_pr", None)
        obj = object.__new__(owner_cls)
        try:
            sys.modules["hermes_cli.profiles"] = stub
            if saved_pr is not None:
                mod._pr = lambda *a, **kw: calls.append(a)
            obj._handle_export_command(fx.get("command") or "/export")
            return "printed" if calls else "silent"
        finally:
            if saved_prof is None:
                sys.modules.pop("hermes_cli.profiles", None)
            else:
                sys.modules["hermes_cli.profiles"] = saved_prof
            if saved_pr is not None:
                mod._pr = saved_pr

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
