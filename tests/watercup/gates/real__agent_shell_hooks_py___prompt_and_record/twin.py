"""twin for agent/shell_hooks.py:_prompt_and_record."""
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
    PY_MODULE = "agent/shell_hooks.py"
    PY_FN = "_prompt_and_record"
    C_FN = "_prompt_and_record"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        _buf = io.StringIO()
        try:
            with contextlib.redirect_stdout(_buf):
                r = self._fn(fx.get("event") or "e", fx.get("command") or "c", accept_hooks=False)
            return str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
