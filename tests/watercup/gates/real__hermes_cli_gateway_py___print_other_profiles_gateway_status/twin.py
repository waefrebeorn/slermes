"""twin for hermes_cli/gateway.py:_print_other_profiles_gateway_status."""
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
    PY_FN = "_print_other_profiles_gateway_status"
    C_FN = "_print_other_profiles_gateway_status"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import io as _io
        import contextlib as _cl
        _buf = _io.StringIO()
        stub = types.ModuleType("hermes_cli.profiles")
        stub.get_active_profile_name = lambda: fx.get("current")
        procs = [types.SimpleNamespace(profile=p.get("profile"), pid=p.get("pid")) for p in (fx.get("procs") or [])]
        saved_mod = sys.modules.get("hermes_cli.profiles")
        saved_find = mod.find_profile_gateway_processes
        try:
            sys.modules["hermes_cli.profiles"] = stub
            mod.find_profile_gateway_processes = lambda: list(procs)
            with _cl.redirect_stdout(_buf):
                self._fn()
            return "|".join(_buf.getvalue().splitlines())
        finally:
            if saved_mod is None:
                sys.modules.pop("hermes_cli.profiles", None)
            else:
                sys.modules["hermes_cli.profiles"] = saved_mod
            mod.find_profile_gateway_processes = saved_find

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
