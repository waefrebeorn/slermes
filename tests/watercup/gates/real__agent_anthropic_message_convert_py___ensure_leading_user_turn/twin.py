"""twin for agent/anthropic_message_convert.py:_ensure_leading_user_turn."""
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
    PY_MODULE = "agent/anthropic_message_convert.py"
    PY_FN = "_ensure_leading_user_turn"
    C_FN = "_ensure_leading_user_turn"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        result = fx.get("result") or []
        try:
            r = self._fn(result)
            return "returned" if r is None else "value"
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
