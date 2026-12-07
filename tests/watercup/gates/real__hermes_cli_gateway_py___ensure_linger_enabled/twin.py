"""twin for hermes_cli/gateway.py:_ensure_linger_enabled."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway.py"
    PY_FN = "_ensure_linger_enabled"
    C_FN = "_ensure_linger_enabled"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_t = mod.is_termux
        saved_l = mod.is_linux
        calls = {"t": 0, "l": 0}
        try:
            mod.is_termux = lambda: calls.__setitem__("t", calls["t"] + 1) or bool(fx.get("is_termux"))
            mod.is_linux = lambda: calls.__setitem__("l", calls["l"] + 1) or bool(fx.get("is_linux"))
            r = self._fn("alice")
            return "%s|%d|%d" % ("1" if r else "0", calls["t"], calls["l"] if not fx.get("is_termux") else 0)
        finally:
            mod.is_termux = saved_t
            mod.is_linux = saved_l

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
