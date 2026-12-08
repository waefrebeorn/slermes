"""twin for agent/message_sanitization.py:_escape_invalid_chars_in_json_strings."""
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
    PY_FN = "_escape_invalid_chars_in_json_strings"
    C_FN = "_escape_invalid_chars_in_json_strings"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        raw = '{"a": "x' + chr(9) + 'y"}'
        return str(self._fn(raw))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
