"""twin for agent/lsp/manager.py:create_from_config."""
import asyncio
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
    PY_MODULE = "agent/lsp/manager.py"
    PY_FN = "create_from_config"
    C_FN = "create_from_config"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            r = self._fn()
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__
        if r is None:
            return "None"
        try:
            return "%s:%s" % (type(r).__name__, r.is_active())
        finally:
            r.shutdown()


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
