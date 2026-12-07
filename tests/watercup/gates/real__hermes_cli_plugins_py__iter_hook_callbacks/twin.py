"""twin for hermes_cli/plugins.py:iter_hook_callbacks."""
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
    PY_FN = "iter_hook_callbacks"
    C_FN = "iter_hook_callbacks"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_get = getattr(mod, "get_plugin_manager", None)
        try:
            if saved_get is not None:
                mod.get_plugin_manager = lambda: types.SimpleNamespace(iter_hook_callbacks=lambda name: tuple(fx.get("callbacks") or []))
            return str(len(self._fn(fx.get("hook_name") or "pre_tool_call")))
        finally:
            if saved_get is not None:
                mod.get_plugin_manager = saved_get

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
