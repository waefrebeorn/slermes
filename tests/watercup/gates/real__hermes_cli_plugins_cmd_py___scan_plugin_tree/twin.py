"""twin for hermes_cli/plugins_cmd.py:_scan_plugin_tree."""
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
    PY_FN = "_scan_plugin_tree"
    C_FN = "_scan_plugin_tree"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_scan_on_install_enabled", None)
        try:
            if saved is not None:
                mod._scan_on_install_enabled = lambda: False
            r = self._fn(Path(tempfile.mkdtemp()), "ident", force=True)
            return "None" if r is None else "value"
        finally:
            if saved is not None:
                mod._scan_on_install_enabled = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
