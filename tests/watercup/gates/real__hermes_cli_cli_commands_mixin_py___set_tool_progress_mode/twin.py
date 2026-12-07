"""twin for hermes_cli/cli_commands_mixin.py:_set_tool_progress_mode."""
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
    PY_FN = "_set_tool_progress_mode"
    C_FN = "_set_tool_progress_mode"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_set_tool_progress_mode" in vars(_v):
                owner_cls = _v
                break
        stub = types.ModuleType("hermes_cli.focus_view")
        stub.normalize_tool_progress_mode = lambda mode: "all"
        saved_fv = sys.modules.get("hermes_cli.focus_view")
        obj = object.__new__(owner_cls)
        obj.agent = None
        try:
            sys.modules["hermes_cli.focus_view"] = stub
            obj._set_tool_progress_mode(fx.get("mode") or "verbose")
            return str(obj.tool_progress_mode)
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
