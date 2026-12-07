"""twin for hermes_cli/plugins_cmd.py:_plugin_status."""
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
    PY_MODULE = "hermes_cli/plugins_cmd.py"
    PY_FN = "_plugin_status"
    C_FN = "_plugin_status"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn("p1", {"p1"}, set()))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
