"""twin for agent/lsp/cli.py:_cmd_status."""
import argparse
import io
import contextlib
import importlib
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
    PY_MODULE = "agent/lsp/cli.py"
    PY_FN = "_cmd_status"
    C_FN = "_cmd_status"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        home = Path(tempfile.mkdtemp(prefix="ve-clihome-"))
        hc = importlib.import_module("hermes_constants")
        hc.get_hermes_home = lambda: home
        buf = io.StringIO()
        with contextlib.redirect_stdout(buf):
            r = self._fn(False)
        lines = buf.getvalue().splitlines()
        return "%s:%s" % (r, lines[0] if lines else "")


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
