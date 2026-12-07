"""twin for hermes_cli/console_engine.py:_choice_help."""
import contextlib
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
    PY_MODULE = "hermes_cli/console_engine.py"
    PY_FN = "_choice_help"
    C_FN = "_choice_help"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        action = types.SimpleNamespace(_choices_actions=[types.SimpleNamespace(dest="x", metavar="X", help="help-x")])
        try:
            r = self._fn(action, fx.get("name") or "x")
            return str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
