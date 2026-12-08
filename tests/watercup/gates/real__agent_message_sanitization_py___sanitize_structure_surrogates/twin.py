"""twin for agent/message_sanitization.py:_sanitize_structure_surrogates."""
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
    PY_FN = "_sanitize_structure_surrogates"
    C_FN = "_sanitize_structure_surrogates"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        payload = {"a": "x" + chr(0xD800) + "y", "b": ["z"]}
        r = self._fn(payload)
        return "%s:%s:%s" % (r, payload["a"], payload["b"])


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
