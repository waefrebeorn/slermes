"""twin for hermes_cli/cli_commands_mixin.py:_handle_heartbeat_command."""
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
    PY_FN = "_handle_heartbeat_command"
    C_FN = "_handle_heartbeat_command"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_handle_heartbeat_command" in vars(_v):
                owner_cls = _v
                break
        obj = object.__new__(owner_cls)
        obj._session_manager = lambda getter, label: None
        obj._get_heartbeat_manager = lambda: None
        r = obj._handle_heartbeat_command(fx.get("cmd") or "/heartbeat")
        return "returned" if r is None else "value"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
