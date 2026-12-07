"""twin for hermes_cli/plugins.py:get_plugin_toolset_keys_nowait."""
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
    PY_FN = "get_plugin_toolset_keys_nowait"
    C_FN = "get_plugin_toolset_keys_nowait"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_nowait_plugin_set", None)
        try:
            if saved is not None:
                mod._nowait_plugin_set = lambda kind, getter: set(fx.get("keys") or [])
            return ",".join(sorted(str(x) for x in self._fn()))
        finally:
            if saved is not None:
                mod._nowait_plugin_set = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
