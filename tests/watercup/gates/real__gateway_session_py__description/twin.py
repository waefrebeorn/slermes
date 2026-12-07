"""twin for gateway/session.py:description."""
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
    PY_FN = "description"
    C_FN = "description"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        from gateway.config import Platform
        src_cls = vars(self._mod).get("SessionSource")
        if src_cls is None:
            return "noclass"
        obj = object.__new__(src_cls)
        obj.platform = Platform.LOCAL
        return str(obj.description)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
