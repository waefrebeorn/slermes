"""twin for hermes_cli/web_server.py:record_selftest."""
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
    PY_MODULE = "hermes_cli/web_server.py"
    PY_FN = "record_selftest"
    C_FN = "record_selftest"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("DashboardHealth")
        if owner_cls is None:
            return "noclass"
        obj = owner_cls()
        obj.record_selftest(True, 200)
        return "%s:%s" % (obj.selftest_status, obj.selftest_http_status)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
