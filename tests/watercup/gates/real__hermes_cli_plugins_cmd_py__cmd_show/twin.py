"""twin for hermes_cli/plugins_cmd.py:cmd_show."""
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
    PY_FN = "cmd_show"
    C_FN = "cmd_show"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            r = self._fn(fx.get("name") or "nope")
            return "returned" if r is None else "value:%s" % str(r)[:40]
        except SystemExit as exc:
            return "exit:%s" % exc.code
        except Exception as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
