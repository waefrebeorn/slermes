"""twin for gateway/status.py:_command_line_belongs_to_profile."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/status.py"
    PY_FN = "_command_line_belongs_to_profile"
    C_FN = "_command_line_belongs_to_profile"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        from pathlib import Path as _P
        saved_inline = mod.inline_bootstrap_argv
        try:
            mod.inline_bootstrap_argv = lambda toks: None
            r = self._fn(fx.get("command") or "", _P("/home/u/.hermes/profiles/" + (fx.get("profile_name") or "work")) if fx.get("profile_name") and fx.get("profile_name") != "default" else _P("/home/u/.hermes"))
            return "1" if r else "0"
        finally:
            mod.inline_bootstrap_argv = saved_inline

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
