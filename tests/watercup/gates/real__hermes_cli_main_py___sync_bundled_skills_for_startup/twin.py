"""twin for hermes_cli/main.py:_sync_bundled_skills_for_startup."""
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
    PY_FN = "_sync_bundled_skills_for_startup"
    C_FN = "_sync_bundled_skills_for_startup"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        stub = types.ModuleType("tools.skills_sync")
        calls = []
        stub.sync_skills = lambda quiet=False: calls.append(quiet)
        saved_t = mod._is_termux_startup_environment
        saved_n = mod._termux_bundled_skills_sync_needed
        saved_m = sys.modules.get("tools.skills_sync")
        try:
            sys.modules["tools.skills_sync"] = stub
            mod._is_termux_startup_environment = lambda env=None: bool(fx.get("is_termux"))
            mod._termux_bundled_skills_sync_needed = lambda: bool(fx.get("sync_needed"))
            r = self._fn()
            return "1" if r else "0"
        finally:
            if saved_m is None:
                sys.modules.pop("tools.skills_sync", None)
            else:
                sys.modules["tools.skills_sync"] = saved_m
            mod._is_termux_startup_environment = saved_t
            mod._termux_bundled_skills_sync_needed = saved_n

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
