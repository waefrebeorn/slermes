"""twin for hermes_cli/update_cmd_fleet.py:_warn_gateway_restart_phase_aborted."""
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
    PY_FN = "_warn_gateway_restart_phase_aborted"
    C_FN = "_warn_gateway_restart_phase_aborted"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            import contextlib as _ctx
            mod = self._mod
            buf = io.StringIO()
            with _ctx.redirect_stdout(buf):
                mod._warn_gateway_restart_phase_aborted(RuntimeError("boom"), [111, 222])
                mod._warn_gateway_restart_phase_aborted(RuntimeError("boom2"), [])
            out = buf.getvalue()
            return "%s:%s:%s" % ("Update incomplete" in out, "111, 222" in out, "serving pre-update code" in out)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
