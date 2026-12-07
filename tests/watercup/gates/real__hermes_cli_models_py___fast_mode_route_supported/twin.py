"""twin for hermes_cli/models.py:_fast_mode_route_supported."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/models.py"
    PY_FN = "_fast_mode_route_supported"
    C_FN = "_fast_mode_route_supported"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(fx.get("model_id") or "claude-sonnet-4-6", fx.get("provider") or "anthropic", fx.get("base_url") or "https://api.anthropic.com"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
