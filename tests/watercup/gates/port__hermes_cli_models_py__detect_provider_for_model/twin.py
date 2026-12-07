"""twin for hermes_cli/models.py:detect_provider_for_model."""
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
    PY_FN = "detect_provider_for_model"
    C_FN = "detect_provider_for_model"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(fx.get("model_name") or "gpt-4o", fx.get("current_provider") or "anthropic")
        return str(r[0]) if isinstance(r, tuple) and r else "None"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
