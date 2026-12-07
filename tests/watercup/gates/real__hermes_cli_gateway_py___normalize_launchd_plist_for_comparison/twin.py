"""twin for hermes_cli/gateway.py:_normalize_launchd_plist_for_comparison."""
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
    PY_FN = "_normalize_launchd_plist_for_comparison"
    C_FN = "_normalize_launchd_plist_for_comparison"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_cli.gateway_launchd")
        stub.normalize_plist_path_for_comparison = lambda text: fx.get("normalized")
        saved = sys.modules.get("hermes_cli.gateway_launchd")
        try:
            sys.modules["hermes_cli.gateway_launchd"] = stub
            return self._fn(fx.get("text") or "")
        finally:
            if saved is None:
                sys.modules.pop("hermes_cli.gateway_launchd", None)
            else:
                sys.modules["hermes_cli.gateway_launchd"] = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
