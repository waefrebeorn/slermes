"""twin for hermes_cli/tools_config.py:install_cua_driver."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/tools_config.py"
    PY_FN = "install_cua_driver"
    C_FN = "install_cua_driver"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_cli._old_updater")
        stub.stop_historical_updater = lambda *a, **kw: None
        saved = sys.modules.get("hermes_cli._old_updater")
        try:
            sys.modules["hermes_cli._old_updater"] = stub
            try:
                r = self._fn()
                return "returned" if r is None else "value"
            except Exception as exc:
                return "exc:%s" % type(exc).__name__
        finally:
            if saved is None:
                sys.modules.pop("hermes_cli._old_updater", None)
            else:
                sys.modules["hermes_cli._old_updater"] = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
