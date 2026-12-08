"""twin for hermes_cli/update_cmd.py:_print_parked_branch_skip_warning."""
import contextlib
import io
import json
import os
import subprocess
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/update_cmd.py"
    PY_FN = "_print_parked_branch_skip_warning"
    C_FN = "_print_parked_branch_skip_warning"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        _buf = io.StringIO()
        try:
            with contextlib.redirect_stdout(_buf):
                r = self._fn(fx.get("arg") or "x")
            _out = _buf.getvalue().strip()
            return (_out or str(r))[:40]
        except Exception as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
