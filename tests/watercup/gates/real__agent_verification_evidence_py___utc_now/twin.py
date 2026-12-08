"""twin for agent/verification_evidence.py:_utc_now."""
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
    PY_MODULE = "agent/verification_evidence.py"
    PY_FN = "_utc_now"
    C_FN = "_utc_now"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn().startswith("20"))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
