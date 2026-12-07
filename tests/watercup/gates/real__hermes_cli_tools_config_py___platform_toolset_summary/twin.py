"""twin for hermes_cli/tools_config.py:_platform_toolset_summary."""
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
    PY_FN = "_platform_toolset_summary"
    C_FN = "_platform_toolset_summary"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn({}, fx.get("platforms") or [])
        return "count:%d" % len(r) if isinstance(r, dict) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
