"""twin for hermes_cli/plugins_cmd.py:_discover_all_plugins."""
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/plugins_cmd.py"
    PY_FN = "_discover_all_plugins"
    C_FN = "_discover_all_plugins"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        empty = tempfile.mkdtemp()
        stub = types.ModuleType("hermes_cli.plugins")
        stub.get_bundled_plugins_dir = lambda: Path(empty)
        stub.discover_entrypoint_manifests = lambda: []
        saved = {}
        for _n in ("_plugins_dir", "_scan_level"):
            if hasattr(mod, _n):
                saved[_n] = getattr(mod, _n)
        saved_stub = sys.modules.get("hermes_cli.plugins")
        try:
            sys.modules["hermes_cli.plugins"] = stub
            if "_plugins_dir" in saved:
                mod._plugins_dir = lambda: Path(empty)
            if "_scan_level" in saved:
                mod._scan_level = lambda *a, **kw: None
            r = self._fn()
            return "count:%d" % len(r)
        finally:
            if saved_stub is None:
                sys.modules.pop("hermes_cli.plugins", None)
            else:
                sys.modules["hermes_cli.plugins"] = saved_stub
            for _n, _v in saved.items():
                setattr(mod, _n, _v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
