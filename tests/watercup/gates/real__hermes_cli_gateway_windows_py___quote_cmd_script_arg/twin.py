"""twin for hermes_cli/gateway_windows.py:_quote_cmd_script_arg."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway_windows.py"
    PY_FN = "_quote_cmd_script_arg"
    C_FN = "_quote_cmd_script_arg"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            return str(self._fn(fx.get("value") or ""))
        except ValueError:
            return "raise:ValueError"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
