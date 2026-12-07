"""twin for hermes_cli/plugins.py:get_plugin_commands."""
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
    PY_FN = "get_plugin_commands"
    C_FN = "get_plugin_commands"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_ensure_plugins_discovered", None)
        try:
            if saved is not None:
                mod._ensure_plugins_discovered = lambda: types.SimpleNamespace(_plugin_commands=dict(fx.get("commands") or {}))
            r = self._fn()
            return ",".join(sorted(str(k) for k in r.keys()))
        finally:
            if saved is not None:
                mod._ensure_plugins_discovered = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
