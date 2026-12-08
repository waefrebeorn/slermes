"""twin for hermes_cli/loops.py:migrate_loop_to_session."""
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
    PY_MODULE = "hermes_cli/loops.py"
    PY_FN = "migrate_loop_to_session"
    C_FN = "migrate_loop_to_session"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(fx.get("old") or "", fx.get("new") or "x"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
