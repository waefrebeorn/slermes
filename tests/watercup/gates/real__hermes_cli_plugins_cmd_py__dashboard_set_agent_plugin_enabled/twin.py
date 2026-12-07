"""twin for hermes_cli/plugins_cmd.py:dashboard_set_agent_plugin_enabled."""
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/plugins_cmd.py"
    PY_FN = "dashboard_set_agent_plugin_enabled"
    C_FN = "dashboard_set_agent_plugin_enabled"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_resolve_plugin_key", None)
        try:
            if saved is not None:
                mod._resolve_plugin_key = lambda name: None
            r = self._fn(fx.get("name") or "nope", enabled=True)
            return str(r.get("ok")) if isinstance(r, dict) else str(r)
        finally:
            if saved is not None:
                mod._resolve_plugin_key = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
