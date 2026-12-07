"""twin for hermes_cli/plugins.py:_ensure_plugins_discovered."""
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
    PY_FN = "_ensure_plugins_discovered"
    C_FN = "_ensure_plugins_discovered"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        calls = []
        fake_mgr = types.SimpleNamespace(discover_and_load=lambda force=False: calls.append(force))
        saved_get = getattr(mod, "get_plugin_manager", None)
        try:
            if saved_get is not None:
                mod.get_plugin_manager = lambda: fake_mgr
            r = self._fn(force=bool(fx.get("force")))
            return "%s|%s" % ("same" if r is fake_mgr else "other", calls)
        finally:
            if saved_get is not None:
                mod.get_plugin_manager = saved_get

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
