"""twin for hermes_cli/plugins.py:fire_pre_command_hook."""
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
    PY_FN = "fire_pre_command_hook"
    C_FN = "fire_pre_command_hook"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_get = getattr(mod, "get_plugin_manager", None)
        try:
            if saved_get is not None:
                mod.get_plugin_manager = lambda: types.SimpleNamespace(has_hook=lambda name: False, invoke_hook=lambda *a, **kw: [])
            r = self._fn(surface="cli", command="status", alias_used="status", args_raw="")
            return "silent" if r is None else "value"
        finally:
            if saved_get is not None:
                mod.get_plugin_manager = saved_get

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
