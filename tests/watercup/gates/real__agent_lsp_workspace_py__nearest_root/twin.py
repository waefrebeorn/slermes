"""twin for agent/lsp/workspace.py:nearest_root."""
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
    PY_MODULE = "agent/lsp/workspace.py"
    PY_FN = "nearest_root"
    C_FN = "nearest_root"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        root = Path(tempfile.mkdtemp(prefix="ve-near-"))
        (root / "pyproject.toml").write_text("[project]\n", encoding="utf-8")
        sub = root / "sub"
        sub.mkdir()
        (sub / "f.py").write_text("x=1\n", encoding="utf-8")
        r = self._fn(str(sub / "f.py"), ["pyproject.toml"])
        return str(r == str(root))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
