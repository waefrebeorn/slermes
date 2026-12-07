"""twin for agent/relay_runtime.py:register_session_initializer."""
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
    PY_FN = "register_session_initializer"
    C_FN = "register_session_initializer"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "register_session_initializer" in vars(_v):
                owner_cls = _v
                break
        import threading as _th
        obj = object.__new__(owner_cls)
        obj._session_initializers = {}
        obj._initializer_lock = _th.Lock()
        obj.register_session_initializer(fx.get("name") or "init1", lambda host, ctx: None)
        return ",".join(sorted(obj._session_initializers.keys()))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
