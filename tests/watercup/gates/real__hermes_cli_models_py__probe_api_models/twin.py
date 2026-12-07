"""twin for hermes_cli/models.py:probe_api_models."""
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
    PY_FN = "probe_api_models"
    C_FN = "probe_api_models"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(fx.get("api_key") or "k", fx.get("base_url") or "")
        if isinstance(r, dict):
            return "None" if r.get("models") is None else "models"
        return str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
