"""twin for speech/wake_word/listener.py:_run."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "speech/wake_word/listener.py"
    PY_FN = "_run"
    C_FN = "_run"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_run" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        import threading as _th
        obj = object.__new__(owner_cls)
        obj.engine = types.SimpleNamespace(frame_length=1280)
        def _boom(fl):
            raise RuntimeError("boom")
        obj._open_capture = _boom
        ready = _th.Event()
        errors = []
        try:
            r = obj._run(ready, errors)
            return "errors:%d" % len(errors)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
