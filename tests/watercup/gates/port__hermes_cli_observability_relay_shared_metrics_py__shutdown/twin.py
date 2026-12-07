"""twin for hermes_cli/observability/relay_shared_metrics.py:shutdown."""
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
    PY_FN = "shutdown"
    C_FN = "shutdown"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("_Runtime")
        if owner_cls is None:
            for _v in vars(self._mod).values():
                if isinstance(_v, type) and "shutdown" in vars(_v):
                    owner_cls = _v
                    break
        if owner_cls is None:
            return "noclass"
        mod = self._mod
        saved_enabled = getattr(mod, "enabled", None)
        obj = object.__new__(owner_cls)
        obj._owner_scope = lambda: contextlib.nullcontext()
        obj._registered = False
        try:
            if saved_enabled is not None:
                mod.enabled = lambda: False
            r = obj.shutdown()
            return "returned" if r is None else "value"
        finally:
            if saved_enabled is not None:
                mod.enabled = saved_enabled

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
