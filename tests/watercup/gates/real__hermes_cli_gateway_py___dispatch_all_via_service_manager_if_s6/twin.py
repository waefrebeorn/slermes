"""twin for hermes_cli/gateway.py:_dispatch_all_via_service_manager_if_s6."""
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
    PY_FN = "_dispatch_all_via_service_manager_if_s6"
    C_FN = "_dispatch_all_via_service_manager_if_s6"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        calls = []
        class _Mgr:
            def list_profile_gateways(self):
                return list(fx.get("profiles") or [])
            def stop(self, name):
                calls.append("stop:" + name)
            def restart(self, name):
                calls.append("restart:" + name)
        stub = types.ModuleType("hermes_cli.service_manager")
        stub.detect_service_manager = lambda: fx.get("manager")
        stub.get_service_manager = lambda: _Mgr()
        saved_mod = sys.modules.get("hermes_cli.service_manager")
        try:
            sys.modules["hermes_cli.service_manager"] = stub
            r = self._fn(fx.get("action") or "stop")
            if not r:
                return "False"
            if not calls:
                return "True|none"
            return "True|" + "|".join(calls)
        finally:
            if saved_mod is None:
                sys.modules.pop("hermes_cli.service_manager", None)
            else:
                sys.modules["hermes_cli.service_manager"] = saved_mod

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
