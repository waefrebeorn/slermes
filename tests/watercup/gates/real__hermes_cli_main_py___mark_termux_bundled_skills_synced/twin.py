"""twin for hermes_cli/main.py:_mark_termux_bundled_skills_synced."""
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
    PY_FN = "_mark_termux_bundled_skills_synced"
    C_FN = "_mark_termux_bundled_skills_synced"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile
        td = Path(tempfile.mkdtemp())
        stamp = td / "skills" / ".termux_bundled_sync_stamp"
        saved_t = mod._is_termux_startup_environment
        saved_p = mod._termux_bundled_skills_stamp_path
        saved_f = mod._termux_bundled_skills_fingerprint
        try:
            mod._is_termux_startup_environment = lambda env=None: bool(fx.get("is_termux"))
            mod._termux_bundled_skills_stamp_path = lambda: stamp
            mod._termux_bundled_skills_fingerprint = lambda: fx.get("fingerprint") or "fp1"
            self._fn()
            return stamp.read_text().strip() if stamp.exists() else "none"
        finally:
            mod._is_termux_startup_environment = saved_t
            mod._termux_bundled_skills_stamp_path = saved_p
            mod._termux_bundled_skills_fingerprint = saved_f

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
