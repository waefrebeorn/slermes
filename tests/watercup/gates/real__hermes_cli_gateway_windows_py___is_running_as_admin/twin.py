"""twin for hermes_cli/gateway_windows.py:_is_running_as_admin."""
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
    PY_FN = "_is_running_as_admin"
    C_FN = "_is_running_as_admin"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_dir_acl")
        stub.process_is_elevated = lambda: bool(fx.get("elevated"))
        saved_acl = sys.modules.get("hermes_dir_acl")
        try:
            sys.modules["hermes_dir_acl"] = stub
            return str(self._fn())
        finally:
            if saved_acl is None:
                sys.modules.pop("hermes_dir_acl", None)
            else:
                sys.modules["hermes_dir_acl"] = saved_acl

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
