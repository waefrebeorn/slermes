"""twin for cli.py:main."""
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
    PY_FN = "main"
    C_FN = "main"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        saved_argv = list(sys.argv)
        try:
            sys.argv = fx.get("argv") or ["hermes", "--help"]
            try:
                r = self._fn()
                return "returned:%s" % r
            except SystemExit as exc:
                return "exit:%s" % exc.code
        finally:
            sys.argv = saved_argv

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
