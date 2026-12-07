"""twin for tools/process_registry.py:wait_for_pending_completions."""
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
    PY_FN = "wait_for_pending_completions"
    C_FN = "wait_for_pending_completions"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cls = vars(self._mod)["ProcessRegistry"]
        import queue as _queue_mod
        obj = object.__new__(cls)
        import threading as _th
        obj._lock = _th.RLock()
        obj.completion_queue = _queue_mod.Queue()
        obj._running = {}
        obj._finished = {}
        obj._completion_consumed = set()
        obj._poll_observed = set()
        try:
            r = obj.wait_for_pending_completions(timeout=float(fx.get("timeout") or 0.1))
            return ",".join(sorted(r.keys())) if isinstance(r, dict) else str(r)[:40]
        except TypeError:
            r = obj.wait_for_pending_completions(float(fx.get("timeout") or 0.1))
            return ",".join(sorted(r.keys())) if isinstance(r, dict) else str(r)[:40]
        except Exception as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
