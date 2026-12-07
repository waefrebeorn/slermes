"""twin for tools/terminal_tool.py:_tenv."""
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
    PY_MODULE = "tools/terminal_tool.py"
    PY_FN = "_tenv"
    C_FN = "_tenv"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            saved_env = os.environ.get("TERMINAL_ENV")
            os.environ["TERMINAL_ENV"] = "local"
            try:
                r = self._fn(fx.get("name") or "TERMINAL_ENV")
            finally:
                if saved_env is None:
                    os.environ.pop("TERMINAL_ENV", None)
                else:
                    os.environ["TERMINAL_ENV"] = saved_env
            return str(r) if r else "empty"
        except Exception as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
