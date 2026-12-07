"""twin for hermes_cli/gateway.py:_probe_loop_tick_socket_sustained."""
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
    PY_FN = "_probe_loop_tick_socket_sustained"
    C_FN = "_probe_loop_tick_socket_sustained"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import time as _time
        saved_probe = mod._probe_loop_tick_socket
        saved_sleep = _time.sleep
        seq = list(fx.get("sequence") or [])
        calls = {"n": 0, "sleep": 0}
        try:
            def _fake_probe(pid, home, timeout=1.0):
                v = seq[calls["n"]] if calls["n"] < len(seq) else None
                calls["n"] += 1
                return v
            mod._probe_loop_tick_socket = _fake_probe
            _time.sleep = lambda s: calls.__setitem__("sleep", calls["sleep"] + 1)
            r = self._fn(42, None, timeout=1.0, strikes=int(fx.get("strikes") or 3), gap_s=0.2)
            res = "none" if r is None else ("1" if r else "0")
            return "%s|%d|%d" % (res, calls["n"], calls["sleep"])
        finally:
            mod._probe_loop_tick_socket = saved_probe
            _time.sleep = saved_sleep

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
