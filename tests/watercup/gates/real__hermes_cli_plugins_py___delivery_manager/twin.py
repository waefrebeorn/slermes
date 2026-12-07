"""twin for hermes_cli/plugins.py:_delivery_manager."""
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
    PY_FN = "_delivery_manager"
    C_FN = "_delivery_manager"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        fake = types.SimpleNamespace(_discovered=True)
        saved = {k: getattr(mod, k, None) for k in ("get_plugin_manager", "_join_background_discovery")}
        saved_abandoned = getattr(mod, "_delivery_join_abandoned", False)
        try:
            if saved.get("get_plugin_manager") is not None:
                mod.get_plugin_manager = lambda: fake
            if saved.get("_join_background_discovery") is not None:
                mod._join_background_discovery = lambda *a, **kw: False
            mod._delivery_join_abandoned = True
            r = self._fn()
            return "same" if r is fake else "other"
        finally:
            if saved.get("get_plugin_manager") is not None:
                mod.get_plugin_manager = saved["get_plugin_manager"]
            if saved.get("_join_background_discovery") is not None:
                mod._join_background_discovery = saved["_join_background_discovery"]
            mod._delivery_join_abandoned = saved_abandoned

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
