"""twin for hermes_cli/web_server.py:snapshot."""
import asyncio
import contextlib
import importlib
import io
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
    PY_MODULE = "hermes_cli/web_server.py"
    PY_FN = "snapshot"
    C_FN = "snapshot"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("DashboardHealth")
        if owner_cls is None:
            return "noclass"
        obj = owner_cls()
        r = obj.snapshot()
        return "%s:%s:%s" % (r.get("status"), r.get("recent_unhandled_errors"), r.get("selftest"))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
