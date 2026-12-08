"""twin for hermes_cli/nous_account.py:_parse_iso_timestamp."""
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/nous_account.py"
    PY_FN = "_parse_iso_timestamp"
    C_FN = "_parse_iso_timestamp"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(fx.get("value")))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
