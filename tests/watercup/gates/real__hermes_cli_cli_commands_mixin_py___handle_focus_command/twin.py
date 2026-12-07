"""twin for hermes_cli/cli_commands_mixin.py:_handle_focus_command."""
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
    PY_FN = "_handle_focus_command"
    C_FN = "_handle_focus_command"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_handle_focus_command" in vars(_v):
                owner_cls = _v
                break
        colors_stub = types.ModuleType("hermes_cli.colors")
        colors_stub.Colors = object
        fv_stub = types.ModuleType("hermes_cli.focus_view")
        fv_stub.FOCUS_CONFIG_KEY = "display.focus_view_enabled"
        fv_stub.FOCUS_TOOL_PROGRESS_MODE = "tool_progress_mode"
        fv_stub.format_focus_status = lambda *a, **kw: "status"
        fv_stub.format_focus_toggle_message = lambda *a, **kw: "toggle"
        fv_stub.normalize_tool_progress_mode = lambda v: v
        fv_stub.resolve_focus_arg = lambda arg, current: ("usage", None)
        saved_colors = sys.modules.get("hermes_cli.colors")
        saved_fv = sys.modules.get("hermes_cli.focus_view")
        mod = self._mod
        calls = []
        saved_cp = getattr(mod, "_cp", None)
        obj = object.__new__(owner_cls)
        obj._focus_view_enabled = False
        try:
            sys.modules["hermes_cli.colors"] = colors_stub
            sys.modules["hermes_cli.focus_view"] = fv_stub
            if saved_cp is not None:
                mod._cp = lambda *a, **kw: calls.append(a)
            obj._handle_focus_command(fx.get("cmd_original") or "/focus bogus")
            return "printed" if calls else "silent"
        finally:
            if saved_colors is None:
                sys.modules.pop("hermes_cli.colors", None)
            else:
                sys.modules["hermes_cli.colors"] = saved_colors
            if saved_fv is None:
                sys.modules.pop("hermes_cli.focus_view", None)
            else:
                sys.modules["hermes_cli.focus_view"] = saved_fv
            if saved_cp is not None:
                mod._cp = saved_cp

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
