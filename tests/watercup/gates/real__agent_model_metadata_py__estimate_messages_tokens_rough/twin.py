"""twin for agent/model_metadata.py:estimate_messages_tokens_rough."""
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
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "estimate_messages_tokens_rough"
    C_FN = "estimate_messages_tokens_rough"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            r = self._fn(fx.get("messages") or [{"role": "user", "content": "hi"}])
            return str(r)[:40]
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
