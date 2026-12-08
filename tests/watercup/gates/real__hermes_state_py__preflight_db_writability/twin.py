"""twin for hermes_state.py:preflight_db_writability."""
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
    PY_MODULE = "hermes_state.py"
    PY_FN = "preflight_db_writability"
    C_FN = "preflight_db_writability"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        fn = getattr(self._mod, "preflight_db_writability", None)
        if fn is None:
            return "nofn"
        _td = tempfile.mkdtemp()
        try:
            r = fn(Path(_td) / "state.db")
            return "returned" if r is None else "value"
        except Exception as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
