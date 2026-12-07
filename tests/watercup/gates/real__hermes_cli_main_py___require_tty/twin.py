"""twin for hermes_cli/main.py:_require_tty."""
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
    PY_FN = "_require_tty"
    C_FN = "_require_tty"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import sys as _sys
        saved_stdin = _sys.stdin
        class _FakeStdin:
            def isatty(self):
                return bool(fx.get("is_tty"))
        try:
            _sys.stdin = _FakeStdin()
            try:
                self._fn(fx.get("command_name") or "setup")
                return "ok"
            except SystemExit as e:
                return "exit:%s" % e.code
        finally:
            _sys.stdin = saved_stdin

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
