"""twin for hermes_cli/cli_commands_mixin.py:_handle_timestamps_command."""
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
    PY_FN = "_handle_timestamps_command"
    C_FN = "_handle_timestamps_command"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_handle_timestamps_command" in vars(_v):
                owner_cls = _v
                break
        calls = []
        obj = object.__new__(owner_cls)
        obj.show_timestamps = False
        obj._toggle_setting = lambda *a, **kw: calls.append(kw.get("config_key"))
        obj._handle_timestamps_command(fx.get("cmd_original") or "/timestamps on")
        return "%s|%s" % (obj.show_timestamps, calls[0] if calls else "none")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
