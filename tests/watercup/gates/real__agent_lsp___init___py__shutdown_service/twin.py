"""twin for agent/lsp/__init__.py:shutdown_service."""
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
    PY_MODULE = "agent/lsp/__init__.py"
    PY_FN = "shutdown_service"
    C_FN = "shutdown_service"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn())


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
