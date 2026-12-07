"""twin for agent/chat_completion_helpers.py:_format_message."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/chat_completion_helpers.py"
    PY_FN = "_format_message"
    C_FN = "_format_message"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cls = vars(self._mod).get("ProviderStreamError")
        if cls is None:
            return "noclass"
        obj = cls.__new__(cls)
        obj.body = fx.get("body") or {"error": {"code": "rate_limited", "message": "slow down"}}
        obj.status_code = fx.get("status_code") or 429
        return str(obj._format_message())

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
