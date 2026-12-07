"""twin for tools/environments/local.py:_resolve_shell_init_files."""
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
    PY_FN = "_resolve_shell_init_files"
    C_FN = "_resolve_shell_init_files"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_read_terminal_shell_init_config", None)
        try:
            if saved is not None:
                mod._read_terminal_shell_init_config = lambda: ([], False)
            r = self._fn()
            return "count:%d" % len(r) if isinstance(r, list) else str(r)
        finally:
            if saved is not None:
                mod._read_terminal_shell_init_config = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
