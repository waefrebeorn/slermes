"""twin for hermes_cli/config.py:format_docker_update_message."""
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
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "format_docker_update_message"
    C_FN = "format_docker_update_message"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn())[:60]

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
