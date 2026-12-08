"""twin for agent/lsp/install.py:_native_binary_candidates."""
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
    PY_FN = "_native_binary_candidates"
    C_FN = "_native_binary_candidates"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(Path(fx.get("base") or "C:/base/tool"), is_windows=True)
        return ",".join(p.suffix or "(none)" for p in r)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
