"""twin for agent/lsp/workspace.py:clear_cache."""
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
    PY_FN = "clear_cache"
    C_FN = "clear_cache"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        self._mod._workspace_cache["x"] = (None, False)
        self._fn()
        return str(len(self._mod._workspace_cache))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
