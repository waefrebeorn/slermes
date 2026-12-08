"""twin for agent/lsp/install.py:try_install."""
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
    PY_FN = "try_install"
    C_FN = "try_install"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        home = Path(tempfile.mkdtemp(prefix="ve-lspbin-"))
        hc = importlib.import_module("hermes_constants")
        hc.get_hermes_home = lambda: home
        return str(self._fn(fx.get("pkg") or "zz-nonexistent-pkg-xyz", strategy="manual"))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
