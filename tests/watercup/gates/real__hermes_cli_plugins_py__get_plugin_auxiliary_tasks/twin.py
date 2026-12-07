"""twin for hermes_cli/plugins.py:get_plugin_auxiliary_tasks."""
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
    PY_FN = "get_plugin_auxiliary_tasks"
    C_FN = "get_plugin_auxiliary_tasks"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_ensure_plugins_discovered", None)
        try:
            if saved is not None:
                mod._ensure_plugins_discovered = lambda: types.SimpleNamespace(_aux_tasks={"b_task": {"key": "b_task"}, "a_task": {"key": "a_task"}})
            r = self._fn()
            return ",".join(str(d.get("key")) for d in r)
        finally:
            if saved is not None:
                mod._ensure_plugins_discovered = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
