"""twin for cli.py:_cprint."""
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
    PY_FN = "_cprint"
    C_FN = "_cprint"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import io as _io, contextlib as _cl
        _buf = _io.StringIO()
        with _cl.redirect_stdout(_buf):
            self._fn(fx.get("text") or "hello-out")
        return "printed" if "hello-out" in _buf.getvalue() else "other:%s" % _buf.getvalue()[:40]

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
