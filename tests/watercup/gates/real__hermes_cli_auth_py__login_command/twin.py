"""twin for hermes_cli/auth.py:login_command."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/auth.py"
    PY_FN = "login_command"
    C_FN = "login_command"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        calls = []
        saved_login = getattr(mod, "_login_nous", None)
        args = types.SimpleNamespace(provider=fx.get("provider") or "nous", timeout=1.0)
        try:
            try:
                self._fn(args)
            except SystemExit:
                return "exited"
            return "called" if calls else "silent"
        finally:
            if saved_login is not None:
                mod._login_nous = saved_login

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
