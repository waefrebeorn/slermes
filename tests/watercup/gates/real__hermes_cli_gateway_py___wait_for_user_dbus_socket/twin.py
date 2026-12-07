"""twin for hermes_cli/gateway.py:_wait_for_user_dbus_socket."""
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
    PY_FN = "_wait_for_user_dbus_socket"
    C_FN = "_wait_for_user_dbus_socket"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_poll = mod.poll_until
        saved_ensure = mod._ensure_user_systemd_env
        saved_ready = mod._user_systemd_socket_ready
        seen = {}
        calls = {"ensure": 0}
        try:
            mod._user_systemd_socket_ready = lambda: bool(fx.get("ready"))
            def _fake_poll(fn, timeout, interval):
                seen.update(fn_is_ready=(fn is mod._user_systemd_socket_ready), timeout=timeout, interval=interval)
                return bool(fx.get("ready"))
            mod.poll_until = _fake_poll
            mod._ensure_user_systemd_env = lambda: calls.__setitem__("ensure", calls["ensure"] + 1)
            r = self._fn(float(fx.get("timeout") or 3.0))
            return "%s|%d" % ("1" if r else "0", calls["ensure"])
        finally:
            mod.poll_until = saved_poll
            mod._ensure_user_systemd_env = saved_ensure
            mod._user_systemd_socket_ready = saved_ready

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
