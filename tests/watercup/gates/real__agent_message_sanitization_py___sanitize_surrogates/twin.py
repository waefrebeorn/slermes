"""twin for agent/message_sanitization.py:_sanitize_surrogates."""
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
    PY_MODULE = "agent/message_sanitization.py"
    PY_FN = "_sanitize_surrogates"
    C_FN = "_sanitize_surrogates"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn("a" + chr(0xD800) + "b"))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
