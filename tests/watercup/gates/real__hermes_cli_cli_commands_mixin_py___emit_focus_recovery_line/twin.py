"""twin for hermes_cli/cli_commands_mixin.py:_emit_focus_recovery_line."""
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
    PY_FN = "_emit_focus_recovery_line"
    C_FN = "_emit_focus_recovery_line"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_emit_focus_recovery_line" in vars(_v):
                owner_cls = _v
                break
        obj = object.__new__(owner_cls)
        obj._focus_hidden_lines = 5
        obj._focus_last_counted_tool = "toolX"
        obj._focus_view_enabled = False
        obj._emit_focus_recovery_line()
        return "%s|%s" % (obj._focus_hidden_lines, obj._focus_last_counted_tool)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
