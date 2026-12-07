"""twin for agent/relay_runtime.py:rotate_session_scope."""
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
    PY_FN = "rotate_session_scope"
    C_FN = "rotate_session_scope"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "rotate_session_scope" in vars(_v):
                _f = vars(_v)["rotate_session_scope"]
                if getattr(_f, "__code__", None) is not None:
                    owner_cls = _v
                    break
        import threading as _th
        obj = object.__new__(owner_cls)
        session = types.SimpleNamespace(lock=_th.Lock(), closing=True, handle="h", segment=3, segment_turns=7, rotate_pending=True)
        r = obj.rotate_session_scope(session, reason="test")
        return str(session.segment)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
