"""twin for hermes_cli/web_routers/profiles.py:_sidebar_db_fingerprint."""
import json
import os
import sys
import tempfile
import threading
import types
from collections import OrderedDict
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_routers/profiles.py"
    PY_FN = "_sidebar_db_fingerprint"
    C_FN = "_sidebar_db_fingerprint"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            r = self._fn(Path(fx.get("path") or "nope-missing.db"))
            return "none2" if r == (None, None) else str(r)[:40]
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
