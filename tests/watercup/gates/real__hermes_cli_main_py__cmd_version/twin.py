"""twin for hermes_cli/main.py:cmd_version."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/main.py"
    PY_FN = "cmd_version"
    C_FN = "cmd_version"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        calls = []
        saved = mod._print_version_info
        try:
            mod._print_version_info = lambda check_updates=True: calls.append(check_updates)
            self._fn(types.SimpleNamespace(tag="a"))
            return "printed:%s" % (1 if calls and calls[0] else 0)
        finally:
            mod._print_version_info = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
