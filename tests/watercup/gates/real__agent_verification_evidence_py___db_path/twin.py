"""twin for agent/verification_evidence.py:_db_path."""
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
    PY_FN = "_db_path"
    C_FN = "_db_path"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn().name)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
