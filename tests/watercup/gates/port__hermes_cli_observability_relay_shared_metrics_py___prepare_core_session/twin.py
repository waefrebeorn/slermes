"""twin for hermes_cli/observability/relay_shared_metrics.py:_prepare_core_session."""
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
    PY_FN = "_prepare_core_session"
    C_FN = "_prepare_core_session"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        rt = getattr(mod, "relay_runtime", None)
        saved_key = getattr(rt, "current_profile_key", None) if rt is not None else None
        host = types.SimpleNamespace(profile_key="mine")
        try:
            if rt is not None and saved_key is not None:
                rt.current_profile_key = lambda: "other"
            r = self._fn(host, {})
            return "returned" if r is None else "value"
        finally:
            if rt is not None and saved_key is not None:
                rt.current_profile_key = saved_key

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
