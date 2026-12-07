"""twin for hermes_cli/main.py:_should_background_mcp_startup."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/main.py"
    PY_FN = "_should_background_mcp_startup"
    C_FN = "_should_background_mcp_startup"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_tui = mod._is_tui_chat_launch
        try:
            mod._is_tui_chat_launch = lambda args: bool(fx.get("is_tui_launch"))
            args = types.SimpleNamespace(command=fx.get("command"))
            return "1" if self._fn(args) else "0"
        finally:
            mod._is_tui_chat_launch = saved_tui

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
