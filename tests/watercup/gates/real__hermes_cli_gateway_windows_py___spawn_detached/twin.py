"""twin for hermes_cli/gateway_windows.py:_spawn_detached."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway_windows.py"
    PY_FN = "_spawn_detached"
    C_FN = "_spawn_detached"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_argv = getattr(mod, "_build_gateway_argv", None)
        local_stub = types.ModuleType("tools.environments.local")
        local_stub.gateway_child_env = lambda home=None: {"HERMES_HOME": "/h"}
        saved_local = sys.modules.get("tools.environments.local")
        saved_popen = getattr(mod, "subprocess", None)
        popen_calls = []
        class _FakePopen:
            def __init__(self, argv, **kw):
                popen_calls.append(argv)
                self.pid = 4242
        fake_sub = types.SimpleNamespace(Popen=_FakePopen, DEVNULL=-3)
        try:
            sys.modules["tools.environments.local"] = local_stub
            if saved_argv is not None:
                mod._build_gateway_argv = lambda home=None: (["/py/python.exe", "-m", "x"], "/work", {})
            if saved_popen is not None:
                mod.subprocess = fake_sub
            r = self._fn()
            return "%s|%s" % (r, popen_calls[0][0] if popen_calls else "none")
        finally:
            if saved_local is None:
                sys.modules.pop("tools.environments.local", None)
            else:
                sys.modules["tools.environments.local"] = saved_local
            if saved_argv is not None:
                mod._build_gateway_argv = saved_argv
            if saved_popen is not None:
                mod.subprocess = saved_popen

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
