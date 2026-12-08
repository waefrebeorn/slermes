"""twin for agent/lsp/install.py:_install_pip."""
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
    PY_FN = "_install_pip"
    C_FN = "_install_pip"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("pm")
        def _boom(*a, **k):
            raise RuntimeError("blocked")
        stub.ensure_python_tool = _boom
        sys.modules["pm"] = stub
        return str(self._fn("zz-nonexistent-pkg", "zzbin"))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
