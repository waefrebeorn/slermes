"""twin for agent/lsp/install.py:_install_npm."""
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
    PY_FN = "_install_npm"
    C_FN = "_install_npm"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        home = Path(tempfile.mkdtemp(prefix="ve-lspbin-"))
        hc = importlib.import_module("hermes_constants")
        hc.get_hermes_home = lambda: home
        self._mod._node_package_manager = lambda: "npm"
        self._mod.find_node_executable = lambda _pm: "npm-stub"
        self._mod._run_installer = lambda *a, **k: False
        return str(self._fn("zzpkg", "zzbin"))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
