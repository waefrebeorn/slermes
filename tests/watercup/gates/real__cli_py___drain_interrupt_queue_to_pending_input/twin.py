"""twin for cli.py:_drain_interrupt_queue_to_pending_input."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "cli.py"
    PY_FN = "_drain_interrupt_queue_to_pending_input"
    C_FN = "_drain_interrupt_queue_to_pending_input"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_drain_interrupt_queue_to_pending_input" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        import queue as _queue_mod
        obj = object.__new__(owner_cls)
        obj._interrupt_queue = _queue_mod.Queue()
        obj._pending_input = _queue_mod.Queue()
        r = obj._drain_interrupt_queue_to_pending_input()
        return "returned|%d" % obj._pending_input.qsize()

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
