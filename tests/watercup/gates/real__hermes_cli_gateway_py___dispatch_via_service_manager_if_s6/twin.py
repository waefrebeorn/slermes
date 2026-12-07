"""twin for hermes_cli/gateway.py:_dispatch_via_service_manager_if_s6."""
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
    PY_FN = "_dispatch_via_service_manager_if_s6"
    C_FN = "_dispatch_via_service_manager_if_s6"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        calls = []
        class _Mgr:
            def __getattr__(self, name):
                def _rec(*a, **kw):
                    calls.append("%s:%s" % (name, a[0] if a else ""))
                return _rec
        stub = types.ModuleType("hermes_cli.service_manager")
        class _NotReg(Exception):
            pass
        stub.GatewayNotRegisteredError = _NotReg
        stub.detect_service_manager = lambda: fx.get("manager")
        stub.get_service_manager = lambda: _Mgr()
        stub.register_unregistered_profile_gateway = lambda *a, **kw: None
        saved_mod = sys.modules.get("hermes_cli.service_manager")
        saved_prof = mod._current_profile_name
        try:
            sys.modules["hermes_cli.service_manager"] = stub
            mod._current_profile_name = lambda: fx.get("profile") or "default"
            r = self._fn(fx.get("action") or "start", fx.get("profile"))
            return "%s|%s" % (r, ",".join(calls)) if calls else str(r)
        finally:
            if saved_mod is None:
                sys.modules.pop("hermes_cli.service_manager", None)
            else:
                sys.modules["hermes_cli.service_manager"] = saved_mod
            mod._current_profile_name = saved_prof

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
