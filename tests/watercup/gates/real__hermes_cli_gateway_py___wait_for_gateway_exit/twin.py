"""twin for hermes_cli/gateway.py:_wait_for_gateway_exit."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway.py"
    PY_FN = "_wait_for_gateway_exit"
    C_FN = "_wait_for_gateway_exit"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import io as _io
        import contextlib as _cl
        import time as _time
        stub = types.ModuleType("gateway.status")
        seq = list(fx.get("pid_seq") or [])
        def _next_pid():
            if not seq:
                return None
            if len(seq) == 1:
                return seq[0]
            return seq.pop(0)
        stub.get_running_pid = _next_pid
        stub.get_process_start_time = lambda pid: 111.0
        saved_mod = sys.modules.get("gateway.status")
        saved_term = mod.terminate_pid
        saved_mono = _time.monotonic
        saved_sleep = _time.sleep
        clock = {"t": 0.0}
        calls = {"term": 0, "sleep": 0}
        _buf = _io.StringIO()
        def _mono():
            v = clock["t"]
            clock["t"] += float(fx.get("clock_step") or 1.0)
            return v
        try:
            sys.modules["gateway.status"] = stub
            mod.terminate_pid = lambda pid, force=False, expected_start_time=None: calls.__setitem__("term", calls["term"] + 1)
            _time.monotonic = _mono
            _time.sleep = lambda s: calls.__setitem__("sleep", calls["sleep"] + 1)
            with _cl.redirect_stdout(_buf):
                r = self._fn(timeout=float(fx.get("timeout") or 10.0), force_after=fx.get("force_after"))
            printed = _buf.getvalue().strip()
            return "%s|term:%d|sleeps:%d|%s" % ("1" if r else "0", calls["term"], calls["sleep"], printed)
        finally:
            if saved_mod is None:
                sys.modules.pop("gateway.status", None)
            else:
                sys.modules["gateway.status"] = saved_mod
            mod.terminate_pid = saved_term
            _time.monotonic = saved_mono
            _time.sleep = saved_sleep

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
