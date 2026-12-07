"""twin for hermes_cli/plugins_cmd.py:_user_installed_plugin_dir."""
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
    PY_FN = "_user_installed_plugin_dir"
    C_FN = "_user_installed_plugin_dir"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_sanitize_plugin_name", None)
        def _bad(name, plugins_dir, allow_subdir=False):
            raise ValueError("bad")
        try:
            if saved is not None:
                mod._sanitize_plugin_name = _bad
            r = self._fn(fx.get("name") or "nope")
            return "None" if r is None else str(r)
        finally:
            if saved is not None:
                mod._sanitize_plugin_name = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
