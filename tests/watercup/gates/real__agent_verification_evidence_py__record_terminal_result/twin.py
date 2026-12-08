"""twin for agent/verification_evidence.py:record_terminal_result."""
import json
import os
import sqlite3
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/verification_evidence.py"
    PY_FN = "record_terminal_result"
    C_FN = "record_terminal_result"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(command="", cwd=".", session_id="s", exit_code=0))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
