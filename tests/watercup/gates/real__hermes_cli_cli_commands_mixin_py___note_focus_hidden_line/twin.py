"""twin for hermes_cli/cli_commands_mixin.py:_note_focus_hidden_line."""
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
    PY_FN = "_note_focus_hidden_line"
    C_FN = "_note_focus_hidden_line"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_note_focus_hidden_line" in vars(_v):
                owner_cls = _v
                break
        stub = types.ModuleType("hermes_cli.focus_view")
        stub.would_display_tool_line = lambda saved, name, last: True
        saved_fv = sys.modules.get("hermes_cli.focus_view")
        obj = object.__new__(owner_cls)
        obj._focus_view_enabled = True
        obj._focus_saved_tool_progress = None
        obj._focus_last_counted_tool = None
        obj._focus_hidden_lines = 0
        try:
            sys.modules["hermes_cli.focus_view"] = stub
            obj._note_focus_hidden_line(fx.get("function_name") or "toolX")
            return "%s|%s" % (obj._focus_hidden_lines, obj._focus_last_counted_tool)
        finally:
            if saved_fv is None:
                sys.modules.pop("hermes_cli.focus_view", None)
            else:
                sys.modules["hermes_cli.focus_view"] = saved_fv

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
