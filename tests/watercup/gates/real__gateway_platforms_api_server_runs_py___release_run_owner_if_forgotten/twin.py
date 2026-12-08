"""twin for gateway/platforms/api_server_runs.py:_release_run_owner_if_forgotten."""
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
    PY_MODULE = "gateway/platforms/api_server_runs.py"
    PY_FN = "_release_run_owner_if_forgotten"
    C_FN = "_release_run_owner_if_forgotten"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        obj = types.SimpleNamespace(_run_statuses={}, _active_run_agents={}, _active_run_tasks={}, _run_streams={}, _run_approval_sessions={}, _run_owners={"r1": "scope1"})
        r = self._fn(obj, "r1")
        return "%s:%s" % (r, "r1" in obj._run_owners)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
