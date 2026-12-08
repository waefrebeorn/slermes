"""twin for hermes_cli/update_cmd_fleet.py:_warn_pending_fleet_restart."""
import io
import json
import logging
import os
import queue
import re
import sqlite3
import sys
import tempfile
import threading
import time
import types
from datetime import datetime, timedelta, timezone, UTC
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/update_cmd_fleet.py"
    PY_FN = "_warn_pending_fleet_restart"
    C_FN = "_warn_pending_fleet_restart"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            import contextlib as _ctx
            mod = self._mod
            bufout = io.StringIO()
            buf_err = io.StringIO()
            with _ctx.redirect_stdout(bufout):
                mod._warn_pending_fleet_restart()
            with _ctx.redirect_stderr(buf_err):
                mod._warn_pending_fleet_restart(startup=True)
            return "%s:%d:%d" % ("did not restart running gateways" in bufout.getvalue(), len(bufout.getvalue().splitlines()), len(buf_err.getvalue().splitlines()))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
