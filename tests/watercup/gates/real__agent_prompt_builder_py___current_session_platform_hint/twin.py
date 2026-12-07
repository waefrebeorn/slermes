"""twin for agent/prompt_builder.py:_current_session_platform_hint."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/prompt_builder.py"
    PY_FN = "_current_session_platform_hint"
    C_FN = "_current_session_platform_hint"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        saved = {}
        for _k in ("HERMES_PLATFORM", "HERMES_SESSION_PLATFORM"):
            if _k in os.environ:
                saved[_k] = os.environ.pop(_k)
        try:
            return str(self._fn() or "")
        finally:
            os.environ.update(saved)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
