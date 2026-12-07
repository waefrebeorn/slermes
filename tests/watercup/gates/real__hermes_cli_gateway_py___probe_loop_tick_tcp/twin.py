"""twin for hermes_cli/gateway.py:_probe_loop_tick_tcp."""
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
    PY_FN = "_probe_loop_tick_tcp"
    C_FN = "_probe_loop_tick_tcp"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import socket as _sock
        saved_ping = mod._ping_loop_tick_witness
        seen = {}
        def _fake(family, addr, timeout):
            seen.update(family="AF_INET" if family == _sock.AF_INET else str(family), addr=addr, timeout=timeout)
            rv = fx.get("result")
            return None if rv == "none" else bool(rv)
        try:
            mod._ping_loop_tick_witness = _fake
            r = self._fn(fx.get("port"), fx.get("timeout") or 1.0)
            if r is None:
                return "none"
            return "%s|%s:%s|%s" % ("1" if r else "0", seen.get("addr", ("", 0))[0], seen.get("addr", ("", 0))[1], seen.get("timeout"))
        finally:
            mod._ping_loop_tick_witness = saved_ping

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
