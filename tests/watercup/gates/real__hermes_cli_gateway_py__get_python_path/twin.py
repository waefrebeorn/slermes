"""twin for hermes_cli/gateway.py:get_python_path."""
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
    PY_FN = "get_python_path"
    C_FN = "get_python_path"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_cli._launchers")
        stub.resolve_store_python = lambda root: fx.get("resolved")
        saved = sys.modules.get("hermes_cli._launchers")
        saved_exe = sys.executable
        try:
            sys.modules["hermes_cli._launchers"] = stub
            sys.executable = fx.get("exe_fallback") or "/fallback/python"
            return self._fn()
        finally:
            if saved is None:
                sys.modules.pop("hermes_cli._launchers", None)
            else:
                sys.modules["hermes_cli._launchers"] = saved
            sys.executable = saved_exe

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
