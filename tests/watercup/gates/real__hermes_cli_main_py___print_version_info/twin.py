"""twin for hermes_cli/main.py:_print_version_info."""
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
    PY_FN = "_print_version_info"
    C_FN = "_print_version_info"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        calls = []
        saved_fast = getattr(mod, "_startup_fast", None)
        try:
            if saved_fast is not None:
                mod._startup_fast = types.SimpleNamespace(print_fast_version_info=lambda check_updates=True: calls.append(check_updates))
            self._fn(check_updates=bool(fx.get("check_updates")))
            return "printed:%s" % (1 if calls and calls[0] else 0)
        finally:
            if saved_fast is not None:
                mod._startup_fast = saved_fast

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
