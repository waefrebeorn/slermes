"""twin for hermes_cli/cli_commands_mixin.py:_handle_indicator_command."""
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
    PY_FN = "_handle_indicator_command"
    C_FN = "_handle_indicator_command"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_handle_indicator_command" in vars(_v):
                owner_cls = _v
                break
        mod = self._mod
        calls = []
        saved_cp = getattr(mod, "_cp", None)
        obj = object.__new__(owner_cls)
        obj.config = {"display": {"tui_status_indicator": "emoji"}}
        try:
            if saved_cp is not None:
                mod._cp = lambda *a, **kw: calls.append(a)
            obj._handle_indicator_command(fx.get("cmd") or "/indicator bogus")
            return "printed" if calls else "silent"
        finally:
            if saved_cp is not None:
                mod._cp = saved_cp

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
