"""twin for hermes_cli/gateway.py:_probe_loop_tick_socket."""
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
    PY_FN = "_probe_loop_tick_socket"
    C_FN = "_probe_loop_tick_socket"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import socket as _sock
        stub = types.ModuleType("gateway.shutdown_watchdog")
        class _FakePath:
            def is_socket(self):
                return bool(fx.get("is_socket"))
            def __str__(self):
                return fx.get("path") or "/tmp/tick.sock"
        stub.get_loop_tick_socket_path = lambda home, pid: _FakePath()
        saved_mod = sys.modules.get("gateway.shutdown_watchdog")
        saved_ping = mod._ping_loop_tick_witness
        saved_afunix = getattr(_sock, "AF_UNIX", None)
        seen = {}
        try:
            sys.modules["gateway.shutdown_watchdog"] = stub
            _sock.AF_UNIX = 1
            def _fake(family, addr, timeout):
                seen.update(unix=(family == _sock.AF_UNIX), addr=str(addr))
                rv = fx.get("result")
                return None if rv == "none" else bool(rv)
            mod._ping_loop_tick_witness = _fake
            r = self._fn(int(fx.get("pid") or 42), None, fx.get("timeout") or 1.0)
            if r is None:
                return "none"
            return "%s|AF_UNIX|%s" % ("1" if r else "0", seen.get("addr"))
        finally:
            if saved_mod is None:
                sys.modules.pop("gateway.shutdown_watchdog", None)
            else:
                sys.modules["gateway.shutdown_watchdog"] = saved_mod
            if saved_afunix is None:
                try:
                    del _sock.AF_UNIX
                except AttributeError:
                    pass
            else:
                _sock.AF_UNIX = saved_afunix
            mod._ping_loop_tick_witness = saved_ping

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
