"""twin for hermes_cli/cli_commands_mixin.py:_handle_update_command."""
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
    PY_FN = "_handle_update_command"
    C_FN = "_handle_update_command"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_handle_update_command" in vars(_v):
                owner_cls = _v
                break
        stub = types.ModuleType("hermes_cli.config")
        stub.is_managed = lambda: True
        stub.format_managed_message = lambda action: "managed-msg"
        saved_cfg = sys.modules.get("hermes_cli.config")
        obj = object.__new__(owner_cls)
        try:
            sys.modules["hermes_cli.config"] = stub
            r = obj._handle_update_command()
            return str(r)
        finally:
            if saved_cfg is None:
                sys.modules.pop("hermes_cli.config", None)
            else:
                sys.modules["hermes_cli.config"] = saved_cfg

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
