"""twin for gateway/status.py:write_runtime_status."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/status.py"
    PY_FN = "write_runtime_status"
    C_FN = "write_runtime_status"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_prep = mod._prepare_runtime_status_update
        saved_writer = mod._get_runtime_status_writer
        calls = []
        class _Writer:
            def wait(self, generation, timeout=None):
                return True
            def submit(self, path, payload):
                calls.append(path)
                return 1
        try:
            mod._prepare_runtime_status_update = lambda reload_existing=False, **kw: (Path("/x/gateway_state.json"), {"gateway_state": "running"}, None)
            mod._get_runtime_status_writer = lambda: _Writer()
            r = self._fn()
            return "%s|%s" % (r, "submit" if calls else "none")
        finally:
            mod._prepare_runtime_status_update = saved_prep
            mod._get_runtime_status_writer = saved_writer

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
