"""twin for tools/terminal_tool.py:record_session_cwd."""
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
    PY_MODULE = "tools/terminal_tool.py"
    PY_FN = "record_session_cwd"
    C_FN = "record_session_cwd"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_cwd = getattr(mod, "_session_cwd", None)
        saved_qual = getattr(mod, "_qualify_task_key", None)
        try:
            mod._session_cwd = {}
            if saved_qual is not None:
                mod._qualify_task_key = lambda key: key
            cwd = str(Path(tempfile.mkdtemp()))
            self._fn("s1", cwd)
            return str(mod._session_cwd.get("s1") == cwd)
        finally:
            mod._session_cwd = saved_cwd
            if saved_qual is not None:
                mod._qualify_task_key = saved_qual

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
