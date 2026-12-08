"""twin for gateway/platforms/base.py:__new__."""
import asyncio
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
    PY_MODULE = "gateway/platforms/base.py"
    PY_FN = "__new__"
    C_FN = "__new__"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("EphemeralReply")
        if owner_cls is None:
            return "noclass"
        obj = owner_cls.__new__(owner_cls, fx.get("text") or "hello", fx.get("ttl") or 5)
        return "%s:%s" % (str(obj), getattr(obj, "ttl_seconds", ""))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
