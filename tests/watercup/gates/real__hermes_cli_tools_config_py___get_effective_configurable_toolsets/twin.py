"""twin for hermes_cli/tools_config.py:_get_effective_configurable_toolsets."""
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
    PY_FN = "_get_effective_configurable_toolsets"
    C_FN = "_get_effective_configurable_toolsets"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_projected_plugin_toolsets", None)
        try:
            if saved is not None:
                mod._projected_plugin_toolsets = lambda: []
            r = self._fn()
            return "count:%d" % len(r) if isinstance(r, list) else str(r)
        finally:
            if saved is not None:
                mod._projected_plugin_toolsets = saved


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
