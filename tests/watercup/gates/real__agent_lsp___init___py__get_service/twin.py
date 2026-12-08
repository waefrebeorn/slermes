"""twin for agent/lsp/__init__.py:get_service."""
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
    PY_MODULE = "agent/lsp/__init__.py"
    PY_FN = "get_service"
    C_FN = "get_service"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            r = self._fn()
            return "None" if r is None else "%s:%s" % (type(r).__name__, r.is_active())
        finally:
            try:
                self._mod.shutdown_service()
            except Exception:
                pass


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
