"""twin for agent/verification_evidence.py:classify_verification_command."""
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
    PY_FN = "classify_verification_command"
    C_FN = "classify_verification_command"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(fx.get("command") or "", cwd="."))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
