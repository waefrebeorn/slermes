"""twin for agent/lsp/install.py:_install_go."""
import importlib
import json
import os
import shutil
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/lsp/install.py"
    PY_FN = "_install_go"
    C_FN = "_install_go"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        _orig = shutil.which
        shutil.which = lambda cmd, *a, **k: None if cmd == "go" else _orig(cmd, *a, **k)
        try:
            r = self._fn("example.com/x", "xbin")
        finally:
            shutil.which = _orig
        return str(r)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
