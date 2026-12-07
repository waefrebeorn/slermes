"""twin for hermes_cli/main.py:_termux_bundled_skills_sync_needed."""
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
    PY_FN = "_termux_bundled_skills_sync_needed"
    C_FN = "_termux_bundled_skills_sync_needed"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile, os as _os
        td = Path(tempfile.mkdtemp())
        stamp = td / ".termux_bundled_sync_stamp"
        if fx.get("stamp_content") is not None:
            stamp.write_text(fx.get("stamp_content"))
        saved_t = mod._is_termux_startup_environment
        saved_p = mod._termux_bundled_skills_stamp_path
        saved_f = mod._termux_bundled_skills_fingerprint
        saved_env = _os.environ.get("HERMES_TERMUX_FORCE_SKILLS_SYNC")
        try:
            mod._is_termux_startup_environment = lambda env=None: bool(fx.get("is_termux"))
            mod._termux_bundled_skills_stamp_path = lambda: stamp
            mod._termux_bundled_skills_fingerprint = lambda: fx.get("fingerprint") or "fp1"
            if fx.get("force_env"):
                _os.environ["HERMES_TERMUX_FORCE_SKILLS_SYNC"] = "1"
            else:
                _os.environ.pop("HERMES_TERMUX_FORCE_SKILLS_SYNC", None)
            return "1" if self._fn() else "0"
        finally:
            mod._is_termux_startup_environment = saved_t
            mod._termux_bundled_skills_stamp_path = saved_p
            mod._termux_bundled_skills_fingerprint = saved_f
            if saved_env is None:
                _os.environ.pop("HERMES_TERMUX_FORCE_SKILLS_SYNC", None)
            else:
                _os.environ["HERMES_TERMUX_FORCE_SKILLS_SYNC"] = saved_env

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
