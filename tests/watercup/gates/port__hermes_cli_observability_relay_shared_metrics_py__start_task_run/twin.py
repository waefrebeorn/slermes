"""twin for hermes_cli/observability/relay_shared_metrics.py:start_task_run."""
import contextlib
import contextvars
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
    PY_MODULE = "hermes_cli/observability/relay_shared_metrics.py"
    PY_FN = "start_task_run"
    C_FN = "start_task_run"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        calls = []
        saved_hook = getattr(mod, "_run_task_hook", None)
        try:
            if saved_hook is not None:
                mod._run_task_hook = lambda name, **kw: calls.append(name)
            self._fn(session_id="s1", task_id="t1", platform="cli")
            return calls[0] if calls else "none"
        finally:
            if saved_hook is not None:
                mod._run_task_hook = saved_hook

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
