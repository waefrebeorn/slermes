"""twin for gateway/status.py:clear_takeover_marker."""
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
    PY_FN = "clear_takeover_marker"
    C_FN = "clear_takeover_marker"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile
        td = Path(tempfile.mkdtemp())
        marker = td / ".gateway-takeover.json"
        if fx.get("exists_before"):
            marker.write_text("{}")
        saved = mod._get_takeover_marker_path
        try:
            mod._get_takeover_marker_path = lambda home=None: marker
            self._fn()
            return "gone" if not marker.exists() else "kept"
        finally:
            mod._get_takeover_marker_path = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
