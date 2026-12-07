"""twin for hermes_cli/models.py:deepinfra_base_url."""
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
    PY_FN = "deepinfra_base_url"
    C_FN = "deepinfra_base_url"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(fx.get("section") or {"base_url": " https://x.example/ "}))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
