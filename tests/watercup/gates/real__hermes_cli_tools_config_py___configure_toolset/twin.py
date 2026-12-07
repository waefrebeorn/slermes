"""twin for hermes_cli/tools_config.py:_configure_toolset."""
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
    PY_FN = "_configure_toolset"
    C_FN = "_configure_toolset"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        calls = []
        saved = getattr(mod, "_configure_simple_requirements", None)
        try:
            if saved is not None:
                mod._configure_simple_requirements = lambda ts_key, reconfigure=False: calls.append(ts_key)
            r = self._fn(fx.get("ts_key") or "nope", {})
            return "simple:%s" % (calls[0] if calls else "none")
        finally:
            if saved is not None:
                mod._configure_simple_requirements = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
