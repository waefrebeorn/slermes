"""twin for hermes_cli/console_engine.py:_sessions_repair."""
import argparse
import contextlib
import io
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
    PY_MODULE = "hermes_cli/console_engine.py"
    PY_FN = "_sessions_repair"
    C_FN = "_sessions_repair"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        saved = None
        pa_mod = None
        try:
            import persistence_assembly as _pa
            pa_mod = _pa
            saved = getattr(_pa, "store_location", None)
            if saved is not None:
                _pa.store_location = lambda scope: Path("/nope-exit/db.sqlite")
        except Exception:
            pass
        _buf = io.StringIO()
        try:
            with contextlib.redirect_stdout(_buf):
                r = self._fn(object(), fx.get("args") or [])
            _out = _buf.getvalue().strip()
            return (_out or str(r))[:30]
        except Exception as exc:
            return "exc:%s" % type(exc).__name__
        finally:
            if pa_mod is not None and saved is not None:
                pa_mod.store_location = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
