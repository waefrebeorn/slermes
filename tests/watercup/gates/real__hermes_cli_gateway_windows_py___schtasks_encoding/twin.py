"""twin for hermes_cli/gateway_windows.py:_schtasks_encoding."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway_windows.py"
    PY_FN = "_schtasks_encoding"
    C_FN = "_schtasks_encoding"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import locale as _locale
        saved = _locale.getpreferredencoding
        try:
            _locale.getpreferredencoding = lambda do_setlocale=True: fx.get("encoding")
            return str(self._fn())
        finally:
            _locale.getpreferredencoding = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
