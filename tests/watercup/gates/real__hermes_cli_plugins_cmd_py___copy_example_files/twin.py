"""twin for hermes_cli/plugins_cmd.py:_copy_example_files."""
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
    PY_FN = "_copy_example_files"
    C_FN = "_copy_example_files"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        plugin_dir = Path(tempfile.mkdtemp())
        console = types.SimpleNamespace(print=lambda *a, **kw: None)
        r = self._fn(plugin_dir, console)
        return "returned" if r is None else "value"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
