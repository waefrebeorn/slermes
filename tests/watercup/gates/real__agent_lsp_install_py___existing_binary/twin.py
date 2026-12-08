"""twin for agent/lsp/install.py:_existing_binary."""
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
    PY_FN = "_existing_binary"
    C_FN = "_existing_binary"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        home = Path(tempfile.mkdtemp(prefix="ve-lspbin-"))
        hc = importlib.import_module("hermes_constants")
        hc.get_hermes_home = lambda: home
        return str(self._fn(fx.get("name") or "zz-nonexistent-binary-xyz", is_windows=False))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
