"""twin for hermes_cli/main.py:_exit_after_oneshot."""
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
    PY_FN = "_exit_after_oneshot"
    C_FN = "_exit_after_oneshot"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import os as _os, sys as _sys
        flushed = []
        class _Stream:
            def flush(self):
                flushed.append(1)
        saved_out = _sys.stdout
        saved_err = _sys.stderr
        saved_exit = _os._exit
        codes = []
        try:
            _sys.stdout = _Stream()
            _sys.stderr = _Stream()
            _os._exit = lambda code: codes.append(code)
            self._fn(fx.get("rc"))
            return "%s|flush:%d" % (codes[0] if codes else "none", len(flushed))
        finally:
            _sys.stdout = saved_out
            _sys.stderr = saved_err
            _os._exit = saved_exit

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
