"""twin for tools/environments/local.py:_resolve_hermes_bin_dir."""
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
    PY_MODULE = "tools/environments/local.py"
    PY_FN = "_resolve_hermes_bin_dir"
    C_FN = "_resolve_hermes_bin_dir"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_HERMES_BIN_DIR", None)
        try:
            mod._HERMES_BIN_DIR = None
            return "None" if self._fn() is None else "value"
        finally:
            mod._HERMES_BIN_DIR = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
