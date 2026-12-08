"""twin for agent/message_sanitization.py:matches_reasoning_echo_family."""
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
    PY_FN = "matches_reasoning_echo_family"
    C_FN = "matches_reasoning_echo_family"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(fx.get("family") or "deepseek", fx.get("provider"), fx.get("model"), fx.get("base_url")))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
