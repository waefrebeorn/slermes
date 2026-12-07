"""twin for hermes_cli/gateway.py:_gateway_run_args_for_profile."""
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
    PY_FN = "_gateway_run_args_for_profile"
    C_FN = "_gateway_run_args_for_profile"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        stub = types.ModuleType("hermes_cli._launchers")
        stub.runtime_command = lambda root, args: [str(root)] + list(args)
        saved = sys.modules.get("hermes_cli._launchers")
        saved_root = getattr(mod, "PROJECT_ROOT", None)
        try:
            sys.modules["hermes_cli._launchers"] = stub
            if saved_root is not None:
                mod.PROJECT_ROOT = Path("/proj/root")
            r = self._fn(fx.get("profile") or "default")
            joined = " ".join(str(x) for x in r)
            return joined.replace("\\", "/").replace("/proj/root", "ROOT")
        finally:
            if saved is None:
                sys.modules.pop("hermes_cli._launchers", None)
            else:
                sys.modules["hermes_cli._launchers"] = saved
            if saved_root is not None:
                mod.PROJECT_ROOT = saved_root

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
