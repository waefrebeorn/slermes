"""twin for gateway/status.py:_get_takeover_marker_path."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/status.py"
    PY_FN = "_get_takeover_marker_path"
    C_FN = "_get_takeover_marker_path"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._get_process_hermes_home
        try:
            mod._get_process_hermes_home = lambda: Path(fx.get("home") or "/home/u/.hermes")
            arg = Path(fx["hermes_home_arg"]) if fx.get("hermes_home_arg") else None
            _s = str(self._fn(arg)).replace("\\", "/")
            import re as _re
            return _re.sub(r"^[A-Za-z]:", "", _s)
        finally:
            mod._get_process_hermes_home = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
