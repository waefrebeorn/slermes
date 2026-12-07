"""twin for hermes_cli/cli_commands_mixin.py:_handle_debug_command."""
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
    PY_FN = "_handle_debug_command"
    C_FN = "_handle_debug_command"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_handle_debug_command" in vars(_v):
                owner_cls = _v
                break
        stub = types.ModuleType("hermes_cli.debug")
        calls = []
        stub.run_debug_slash = lambda cmd: calls.append(cmd)
        saved_dbg = sys.modules.get("hermes_cli.debug")
        obj = object.__new__(owner_cls)
        try:
            sys.modules["hermes_cli.debug"] = stub
            obj._handle_debug_command(fx.get("cmd_original") or "/debug local")
            return str(calls[0]) if calls else "none"
        finally:
            if saved_dbg is None:
                sys.modules.pop("hermes_cli.debug", None)
            else:
                sys.modules["hermes_cli.debug"] = saved_dbg

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
