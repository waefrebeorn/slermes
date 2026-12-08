"""twin for hermes_cli/profiles.py:_stop_gateway_process."""
import io
import json
import logging
import os
import queue
import re
import sqlite3
import sys
import tempfile
import threading
import time
import types
from datetime import datetime, timedelta, timezone, UTC
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/profiles.py"
    PY_FN = "_stop_gateway_process"
    C_FN = "profile_stop_gateway_process"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-stopgw-"))
            pd = d / "prof"
            pd.mkdir(parents=True)
            (pd / "gateway.pid").write_text(json.dumps({"pid": 424242, "start_time": 123}), encoding="utf-8")
            saved = sys.modules.get("gateway.status")
            fake = types.ModuleType("gateway.status")
            seen = []
            fake.get_process_start_time = lambda pid: 0
            fake.recorded_gateway_home_conflicts = lambda data, expected_home=None: False
            fake.terminate_pid = lambda pid: seen.append(pid)
            orig_wait = mod._wait_then_force_kill
            try:
                sys.modules["gateway.status"] = fake
                mod._wait_then_force_kill = lambda pids, times: True
                mod._stop_gateway_process(pd)
                empty = d / "empty"
                empty.mkdir()
                mod._stop_gateway_process(empty)
                return "%s:%d" % (seen, len(seen))
            finally:
                if saved is None:
                    sys.modules.pop("gateway.status", None)
                else:
                    sys.modules["gateway.status"] = saved
                mod._wait_then_force_kill = orig_wait
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
