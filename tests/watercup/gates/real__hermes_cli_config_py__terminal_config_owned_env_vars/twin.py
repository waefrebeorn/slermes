"""twin for hermes_cli/config.py:terminal_config_owned_env_vars."""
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
    PY_FN = "terminal_config_owned_env_vars"
    C_FN = "terminal_config_owned_env_vars"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            r = self._fn(fx.get("terminal_config") or {})
            return "count:%d" % len(r) if isinstance(r, (set, frozenset)) else str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
