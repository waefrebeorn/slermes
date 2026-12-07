"""twin for agent/conversation_compression.py:_join_cancelled_worker."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/conversation_compression.py"
    PY_FN = "_join_cancelled_worker"
    C_FN = "_join_cancelled_worker"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import concurrent.futures as _cf
        class _Fut:
            def __init__(self, done, exc=None):
                self._done = done
                self._exc = exc
            def result(self, timeout=None):
                if self._exc is not None:
                    raise self._exc
                return 1
            def done(self):
                return self._done
        if fx.get("mode") == "timeout-running":
            fut = _Fut(False, _cf.TimeoutError())
        else:
            fut = _Fut(True)
        return str(self._fn(fut, 0.5))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
