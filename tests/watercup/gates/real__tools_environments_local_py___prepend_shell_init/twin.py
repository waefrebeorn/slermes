"""twin for tools/environments/local.py:_prepend_shell_init."""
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
    PY_MODULE = "tools/environments/local.py"
    PY_FN = "_prepend_shell_init"
    C_FN = "_prepend_shell_init"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(fx.get("cmd") or "echo hi", fx.get("files") or []))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
