"""twin for hermes_cli/observability/relay_shared_metrics.py:__init__."""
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
    PY_FN = "__init__"
    C_FN = "__init__"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "__init__" in vars(_v):
                owner_cls = _v
                break
        owner_cls = vars(self._mod).get("_Runtime")
        if owner_cls is None:
            return "noclass"
        rt = getattr(self._mod, "relay_runtime", None)
        saved = getattr(rt, "get_runtime", None) if rt is not None else None
        try:
            if rt is not None and saved is not None:
                rt.get_runtime = lambda: None
            try:
                owner_cls()
                return "ok"
            except Exception as exc:
                return "exc:%s" % type(exc).__name__
        finally:
            if rt is not None and saved is not None:
                rt.get_runtime = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
