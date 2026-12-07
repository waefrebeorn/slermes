"""twin for hermes_cli/observability/relay_shared_metrics.py:observe_lifecycle."""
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
    PY_FN = "observe_lifecycle"
    C_FN = "observe_lifecycle"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_reconcile = getattr(mod, "_reconcile_send_consent_once", None)
        saved_handles = getattr(mod, "handles_hook", None)
        try:
            if saved_reconcile is not None:
                mod._reconcile_send_consent_once = lambda: None
            if saved_handles is not None:
                mod.handles_hook = lambda name: False
            r = self._fn("nope_hook")
            return "returned" if r is None else "value"
        finally:
            if saved_reconcile is not None:
                mod._reconcile_send_consent_once = saved_reconcile
            if saved_handles is not None:
                mod.handles_hook = saved_handles

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
