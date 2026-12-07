"""twin for gateway/status.py:_gateway_command_subcommand."""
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
    PY_FN = "_gateway_command_subcommand"
    C_FN = "_gateway_command_subcommand"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_inline = mod.command_line_runs_inline_source
        try:
            mod.command_line_runs_inline_source = lambda toks: False
            r = self._fn(fx.get("command"))
            return r if r else "none"
        finally:
            mod.command_line_runs_inline_source = saved_inline

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
