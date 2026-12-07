"""twin for tools/process_registry.py:_prune_if_needed."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/process_registry.py"
    PY_FN = "_prune_if_needed"
    C_FN = "_prune_if_needed"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cls = vars(self._mod)["ProcessRegistry"]
        obj = object.__new__(cls)
        import threading as _th
        obj._lock = _th.RLock()
        obj._running = {}
        obj._finished = {}
        obj._completion_consumed = set()
        obj._poll_observed = set()
        r = obj._prune_if_needed()
        return "%s|%d" % (r, len(obj._finished))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
