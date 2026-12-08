"""twin for agent/lsp/__init__.py:_atexit_shutdown."""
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
    PY_FN = "_atexit_shutdown"
    C_FN = "_atexit_shutdown"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn())


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
