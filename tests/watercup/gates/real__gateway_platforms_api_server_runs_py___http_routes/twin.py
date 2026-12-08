"""twin for gateway/platforms/api_server_runs.py:_http_routes."""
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
    PY_MODULE = "gateway/platforms/api_server_runs.py"
    PY_FN = "_http_routes"
    C_FN = "_http_routes"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        obj = types.SimpleNamespace()
        for _n in ("_handle_runs", "_handle_get_run", "_handle_run_events", "_handle_run_approval", "_handle_run_clarify", "_handle_steer_run", "_handle_resolve_unknown_run", "_handle_stop_run"):
            setattr(obj, _n, _n)
        r = self._fn(obj)
        return ",".join(f"{m} {p}" for m, p, _h in r)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
