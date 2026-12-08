"""twin for agent/lsp/workspace.py:normalize_path."""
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
    PY_FN = "normalize_path"
    C_FN = "normalize_path"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(Path(self._fn(fx.get("path") or "a/../b")).name)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
