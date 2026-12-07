"""twin for gateway/session.py:from_dict."""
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
    PY_MODULE = "gateway/session.py"
    PY_FN = "from_dict"
    C_FN = "from_dict"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        src_cls = vars(self._mod).get("SessionSource")
        if src_cls is None:
            return "noclass"
        try:
            r = src_cls.from_dict(fx.get("data") or {"platform": "local", "chat_id": "1"})
            return "value:%s" % type(r).__name__
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
