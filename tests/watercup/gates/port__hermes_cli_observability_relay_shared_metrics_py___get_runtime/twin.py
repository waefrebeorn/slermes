"""twin for hermes_cli/observability/relay_shared_metrics.py:_get_runtime."""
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
    PY_FN = "_get_runtime"
    C_FN = "_get_runtime"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        rt = getattr(mod, "relay_runtime", None)
        saved_key = getattr(rt, "current_profile_key", None) if rt is not None else None
        saved_runtimes = getattr(mod, "_RUNTIMES", None)
        failed = getattr(mod, "_RUNTIME_FAILED", None)
        try:
            if rt is not None and saved_key is not None:
                rt.current_profile_key = lambda: "pk1"
            if saved_runtimes is not None and failed is not None:
                saved_runtimes["pk1"] = failed
            r = self._fn()
            return "None" if r is None else "value"
        finally:
            if rt is not None and saved_key is not None:
                rt.current_profile_key = saved_key
            if saved_runtimes is not None:
                saved_runtimes.pop("pk1", None)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
