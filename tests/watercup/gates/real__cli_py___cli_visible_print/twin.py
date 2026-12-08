"""twin for hermes_cli/cli_render.py:_cli_visible_print."""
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
import types
from datetime import datetime, timedelta, timezone, UTC
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/cli_render.py"
    PY_FN = "_cli_visible_print"
    C_FN = "_cli_visible_print"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            import cli as _climod
            import contextlib as _ctx
            mod = self._mod
            orig_run = _climod._pt_app_is_running
            orig_cprint = _climod._cprint
            seen = []
            try:
                _climod._pt_app_is_running = lambda: False
                buf = io.StringIO()
                with _ctx.redirect_stdout(buf):
                    mod._cli_visible_print("hello")
                printed = buf.getvalue().strip()
                _climod._pt_app_is_running = lambda: True
                _climod._cprint = lambda t: seen.append(t)
                mod._cli_visible_print("via cprint")
                return "%s:%s" % (printed, seen[0] if seen else "-")
            finally:
                _climod._pt_app_is_running = orig_run
                _climod._cprint = orig_cprint
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
