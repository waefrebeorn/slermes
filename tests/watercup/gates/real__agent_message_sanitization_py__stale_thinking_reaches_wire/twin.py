"""twin for agent/message_sanitization.py:stale_thinking_reaches_wire."""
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
    PY_FN = "stale_thinking_reaches_wire"
    C_FN = "stale_thinking_reaches_wire"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(fx.get("api_mode") or "", fx.get("provider"), fx.get("model"), fx.get("base_url")))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
