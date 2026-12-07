"""twin for agent/relay_runtime.py:for_profile."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/relay_runtime.py"
    PY_FN = "for_profile"
    C_FN = "for_profile"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "for_profile" in vars(_v):
                owner_cls = _v
                break
        import threading as _th
        sentinel_host = object()
        obj = object.__new__(owner_cls)
        obj._hosts = {"k1": sentinel_host}
        obj._lock = _th.Lock()
        r = obj.for_profile("k1", create=False)
        return "same" if r is sentinel_host else "other"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
