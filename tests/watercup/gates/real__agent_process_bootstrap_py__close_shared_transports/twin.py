"""twin for agent/process_bootstrap.py:close_shared_transports."""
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
    PY_MODULE = "agent/process_bootstrap.py"
    PY_FN = "close_shared_transports"
    C_FN = "close_shared_transports"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_SHARED_TRANSPORTS", None)
        try:
            if saved is not None:
                mod._SHARED_TRANSPORTS = {}
            return str(self._fn())
        finally:
            if saved is not None:
                mod._SHARED_TRANSPORTS = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
