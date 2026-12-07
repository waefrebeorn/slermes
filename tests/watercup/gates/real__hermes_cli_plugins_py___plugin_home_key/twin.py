"""twin for hermes_cli/plugins.py:_plugin_home_key."""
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
    PY_FN = "_plugin_home_key"
    C_FN = "_plugin_home_key"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_home = getattr(mod, "get_hermes_home", None)
        saved_key = getattr(mod, "hermes_home_key", None)
        try:
            if saved_home is not None:
                mod.get_hermes_home = lambda: Path(fx.get("home") or "/home/u/.hermes")
            if saved_key is not None:
                mod.hermes_home_key = lambda p: "KEY:" + str(p).replace("\\", "/")
            return str(self._fn())
        finally:
            if saved_home is not None:
                mod.get_hermes_home = saved_home
            if saved_key is not None:
                mod.hermes_home_key = saved_key

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
