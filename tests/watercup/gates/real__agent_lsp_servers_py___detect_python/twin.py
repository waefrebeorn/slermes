"""twin for agent/lsp/servers.py:_detect_python."""
import importlib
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
    PY_MODULE = "agent/lsp/servers.py"
    PY_FN = "_detect_python"
    C_FN = "_detect_python"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(None)
        return str(r is not None)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
