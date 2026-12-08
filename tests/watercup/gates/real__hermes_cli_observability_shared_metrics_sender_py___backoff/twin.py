"""twin for hermes_cli/observability/shared_metrics_sender.py:_backoff."""
import json
import os
import sqlite3
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone, UTC
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/observability/shared_metrics_sender.py"
    PY_FN = "_backoff"
    C_FN = "_backoff"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        base = self._mod._BACKOFF_BASE_SECONDS
        owner_cls = next((v for v in vars(self._mod).values() if isinstance(v, type) and "_backoff" in vars(v)), None)
        if owner_cls is None:
            return "noclass"
        v = object.__new__(owner_cls)._backoff(fx.get("attempt") or 1)
        return str(0 <= v <= base)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
