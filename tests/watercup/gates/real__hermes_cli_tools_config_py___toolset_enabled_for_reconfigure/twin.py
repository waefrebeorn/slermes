"""twin for hermes_cli/tools_config.py:_toolset_enabled_for_reconfigure."""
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
    PY_FN = "_toolset_enabled_for_reconfigure"
    C_FN = "_toolset_enabled_for_reconfigure"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_current_platform_tools", None)
        try:
            if saved is not None:
                mod._current_platform_tools = lambda config, platform: set()
            return str(self._fn(fx.get("ts_key") or "web", {}))
        finally:
            if saved is not None:
                mod._current_platform_tools = saved


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
