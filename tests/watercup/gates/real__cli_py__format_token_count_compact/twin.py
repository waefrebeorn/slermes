"""twin for cli.py:format_token_count_compact."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "cli.py"
    PY_FN = "format_token_count_compact"
    C_FN = "format_token_count_compact"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(int(fx.get("value") or 1500)))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
