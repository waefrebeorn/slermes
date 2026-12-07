"""twin for cron/scheduler.py:_interpreter_shutting_down."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "cron/scheduler.py"
    PY_FN = "_interpreter_shutting_down"
    C_FN = "_interpreter_shutting_down"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("tools.interpreter_shutdown")
        stub.interpreter_shutting_down = lambda exc=None: bool(fx.get("shutting"))
        saved_is = sys.modules.get("tools.interpreter_shutdown")
        try:
            sys.modules["tools.interpreter_shutdown"] = stub
            return str(self._fn())
        finally:
            if saved_is is None:
                sys.modules.pop("tools.interpreter_shutdown", None)
            else:
                sys.modules["tools.interpreter_shutdown"] = saved_is

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
