"""twin for agent/auxiliary_client.py:_release_sync_semaphore_after_stream."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_release_sync_semaphore_after_stream"
    C_FN = "_release_sync_semaphore_after_stream"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import threading as _th
        sem = _th.BoundedSemaphore(1)
        sem.acquire()
        closed = []
        class _Stream:
            def __iter__(self):
                return iter([1, 2])
            def close(self):
                closed.append(1)
        got = list(self._fn(_Stream(), sem))
        released = sem.acquire(blocking=False)
        if released:
            sem.release()
        return "%s|%s|%s" % (got, len(closed), released)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
