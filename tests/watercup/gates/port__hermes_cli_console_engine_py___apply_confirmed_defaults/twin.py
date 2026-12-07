"""twin for hermes_cli/console_engine.py:_apply_confirmed_defaults."""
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
    PY_FN = "_apply_confirmed_defaults"
    C_FN = "_apply_confirmed_defaults"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        args = types.SimpleNamespace(yes=False)
        try:
            r = self._fn(args)
            return str(args.yes)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
