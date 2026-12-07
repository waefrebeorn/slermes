"""twin for hermes_cli/models.py:fetch_openrouter_models."""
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
    PY_FN = "fetch_openrouter_models"
    C_FN = "fetch_openrouter_models"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(cache_only=True)
        return "count:%d" % len(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
