"""twin for hermes_cli/plugins_cmd.py:_is_portable_plugin_dir."""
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
    PY_FN = "_is_portable_plugin_dir"
    C_FN = "_is_portable_plugin_dir"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(tempfile.mkdtemp()))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
