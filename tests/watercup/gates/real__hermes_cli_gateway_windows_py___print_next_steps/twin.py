"""twin for hermes_cli/gateway_windows.py:_print_next_steps."""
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
    PY_FN = "_print_next_steps"
    C_FN = "_print_next_steps"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_home = getattr(mod, "_hermes_home", None)
        import io as _io, contextlib as _cl
        _buf = _io.StringIO()
        try:
            if saved_home is not None:
                mod._hermes_home = lambda: Path("/home/u/.hermes")
            with _cl.redirect_stdout(_buf):
                self._fn()
            out = _buf.getvalue()
            return "status" if "hermes gateway status" in out else "other"
        finally:
            if saved_home is not None:
                mod._hermes_home = saved_home

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
