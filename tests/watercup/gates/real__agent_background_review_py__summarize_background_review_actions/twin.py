"""twin for agent/background_review.py:summarize_background_review_actions."""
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
    PY_MODULE = "agent/background_review.py"
    PY_FN = "summarize_background_review_actions"
    C_FN = "summarize_background_review_actions"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            r = self._fn(fx.get("messages") or [], fx.get("prior") or [])
            return "count:%d" % len(r) if isinstance(r, list) else str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
