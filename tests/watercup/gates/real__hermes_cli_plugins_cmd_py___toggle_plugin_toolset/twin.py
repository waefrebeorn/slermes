"""twin for hermes_cli/plugins_cmd.py:_toggle_plugin_toolset."""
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
    PY_FN = "_toggle_plugin_toolset"
    C_FN = "_toggle_plugin_toolset"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_saved_list_toolset_key", None)
        try:
            if saved is not None:
                mod._saved_list_toolset_key = lambda name: None
            r = self._fn(fx.get("name") or "nope", enable=False, toolset_key="")
            return "returned" if r is None else "value"
        finally:
            if saved is not None:
                mod._saved_list_toolset_key = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
