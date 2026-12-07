"""twin for tools/terminal_tool.py:set_sudo_password_callback."""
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
    PY_FN = "set_sudo_password_callback"
    C_FN = "set_sudo_password_callback"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        tls = getattr(mod, "_callback_tls", None)
        saved = getattr(tls, "sudo_password", None) if tls is not None else None
        cb = lambda *a, **kw: None
        try:
            r = self._fn(cb)
            return "set" if getattr(tls, "sudo_password", None) is cb else "unset"
        finally:
            if tls is not None:
                try:
                    tls.sudo_password = saved
                except Exception:
                    pass

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
