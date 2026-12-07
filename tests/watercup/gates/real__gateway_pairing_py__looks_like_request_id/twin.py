"""twin for gateway/pairing.py:looks_like_request_id."""
import contextlib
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
    PY_MODULE = "gateway/pairing.py"
    PY_FN = "looks_like_request_id"
    C_FN = "looks_like_request_id"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "looks_like_request_id" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        return str(owner_cls.looks_like_request_id(fx.get("value") or "0123456789abcdef"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
