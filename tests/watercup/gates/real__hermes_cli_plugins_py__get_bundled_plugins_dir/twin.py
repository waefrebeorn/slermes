"""twin for hermes_cli/plugins.py:get_bundled_plugins_dir."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/plugins.py"
    PY_FN = "get_bundled_plugins_dir"
    C_FN = "get_bundled_plugins_dir"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_cli.plugin_identity")
        stub.bundled_plugins_dir = lambda: Path(fx.get("dir") or "/bundled/plugins")
        saved_pi = sys.modules.get("hermes_cli.plugin_identity")
        try:
            sys.modules["hermes_cli.plugin_identity"] = stub
            return str(self._fn()).replace("\\", "/")
        finally:
            if saved_pi is None:
                sys.modules.pop("hermes_cli.plugin_identity", None)
            else:
                sys.modules["hermes_cli.plugin_identity"] = saved_pi

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
