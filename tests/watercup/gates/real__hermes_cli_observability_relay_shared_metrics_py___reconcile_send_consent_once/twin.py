"""twin for hermes_cli/observability/relay_shared_metrics.py:_reconcile_send_consent_once."""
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
    PY_FN = "_reconcile_send_consent_once"
    C_FN = "_reconcile_send_consent_once"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_done = getattr(mod, "_consent_reconcile_done", False)
        try:
            mod._consent_reconcile_done = True
            r = self._fn()
            return "returned" if r is None else "value"
        finally:
            mod._consent_reconcile_done = saved_done

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
