"""twin for hermes_cli/web_server.py:_report_port_in_use."""
import asyncio
import contextlib
import importlib
import io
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
    PY_MODULE = "hermes_cli/web_server.py"
    PY_FN = "_report_port_in_use"
    C_FN = "_report_port_in_use"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        fn = self._fn
        if fn is None:
            fn = importlib.import_module("hermes_cli.web_server_lifecycle")._report_port_in_use
        buf = io.StringIO()
        with contextlib.redirect_stdout(buf):
            r = fn("127.0.0.1", 59999)
        lines = buf.getvalue().splitlines()
        return "%s:%s" % (r, lines[0][:50] if lines else "")


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
