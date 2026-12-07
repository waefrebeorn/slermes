"""twin for hermes_cli/plugins.py:get_plugin_manager."""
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
    PY_FN = "get_plugin_manager"
    C_FN = "get_plugin_manager"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _FakeMgr:
            pass
        fake = _FakeMgr()
        saved = {k: getattr(mod, k, None) for k in ("_plugin_manager", "_plugin_home_key")}
        saved_home = dict(getattr(mod, "_plugin_managers_by_home", {}) or {})
        try:
            if saved.get("_plugin_home_key") is not None:
                mod._plugin_home_key = lambda: "hk1"
            if hasattr(mod, "_plugin_managers_by_home"):
                mod._plugin_managers_by_home.clear()
            mod._plugin_manager = fake
            r = self._fn()
            return "same" if r is fake else "other"
        finally:
            if saved.get("_plugin_home_key") is not None:
                mod._plugin_home_key = saved["_plugin_home_key"]
            if hasattr(mod, "_plugin_managers_by_home"):
                mod._plugin_managers_by_home.clear()
                mod._plugin_managers_by_home.update(saved_home)
            mod._plugin_manager = saved.get("_plugin_manager")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
