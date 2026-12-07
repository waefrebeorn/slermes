"""twin for hermes_cli/plugins.py:get_plugin_command_handler."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/plugins.py"
    PY_FN = "get_plugin_command_handler"
    C_FN = "get_plugin_command_handler"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_ensure_plugins_discovered", None)
        def _handler():
            return "ran"
        try:
            if saved is not None:
                mod._ensure_plugins_discovered = lambda: types.SimpleNamespace(_plugin_commands={"mycmd": {"handler": _handler}})
            r = self._fn(fx.get("name") or "mycmd")
            return "handler" if r is _handler else "None"
        finally:
            if saved is not None:
                mod._ensure_plugins_discovered = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
