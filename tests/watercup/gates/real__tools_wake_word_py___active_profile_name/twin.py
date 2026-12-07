"""twin for speech/wake_word/listener.py:_active_profile_name."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "speech/wake_word/listener.py"
    PY_FN = "_active_profile_name"
    C_FN = "_active_profile_name"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_cli.profiles")
        stub.get_active_profile_name = lambda: fx.get("name") or "work"
        saved_prof = sys.modules.get("hermes_cli.profiles")
        had_fn = saved_prof is not None and hasattr(saved_prof, "get_active_profile_name")
        saved_fn = getattr(saved_prof, "get_active_profile_name", None) if had_fn else None
        try:
            if saved_prof is None:
                sys.modules["hermes_cli.profiles"] = stub
            elif had_fn:
                saved_prof.get_active_profile_name = stub.get_active_profile_name
            return str(self._fn())
        finally:
            if saved_prof is None:
                sys.modules.pop("hermes_cli.profiles", None)
            elif had_fn:
                saved_prof.get_active_profile_name = saved_fn

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
