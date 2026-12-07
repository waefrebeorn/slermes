"""twin for hermes_cli/gateway.py:_preflight_user_systemd."""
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
    PY_FN = "_preflight_user_systemd"
    C_FN = "_preflight_user_systemd"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        getpass_stub = types.ModuleType("getpass")
        getpass_stub.getuser = lambda: fx.get("username") or "alice"
        saved_gp = sys.modules.get("getpass")
        saved_env = mod._ensure_user_systemd_env
        saved_ready = mod._user_systemd_socket_ready
        saved_linger = mod.get_systemd_linger_status
        saved_wait = mod._wait_for_user_dbus_socket
        saved_raise = mod._raise_user_systemd_unavailable
        calls = {"raise": 0}
        def _fake_raise(username, reason=None, fix_hint=None):
            calls["raise"] += 1
            raise RuntimeError("unavailable")
        import os as _os2
        saved_getuid = getattr(_os2, "getuid", None)
        try:
            _os2.getuid = lambda: 1000
            sys.modules["getpass"] = getpass_stub
            mod._ensure_user_systemd_env = lambda: None
            mod._user_systemd_socket_ready = lambda: bool(fx.get("socket_ready"))
            mod.get_systemd_linger_status = lambda: (bool(fx.get("linger_enabled")), "ok")
            mod._wait_for_user_dbus_socket = lambda timeout=3.0: bool(fx.get("wait_ok"))
            mod._raise_user_systemd_unavailable = _fake_raise
            try:
                self._fn()
                return "ok|ready" if fx.get("socket_ready") else "ok|waited"
            except RuntimeError:
                return "raise"
        finally:
            if saved_gp is None:
                sys.modules.pop("getpass", None)
            else:
                sys.modules["getpass"] = saved_gp
            mod._ensure_user_systemd_env = saved_env
            mod._user_systemd_socket_ready = saved_ready
            mod.get_systemd_linger_status = saved_linger
            mod._wait_for_user_dbus_socket = saved_wait
            if saved_getuid is None:
                try:
                    del _os2.getuid
                except AttributeError:
                    pass
            else:
                _os2.getuid = saved_getuid
            mod._raise_user_systemd_unavailable = saved_raise

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
