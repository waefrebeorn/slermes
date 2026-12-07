"""twin for gateway/run.py:build_resume_recovery_note."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/run.py"
    PY_FN = "build_resume_recovery_note"
    C_FN = "gw_build_resume_recovery_note_ex"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod.unanswered_tool_calls_record
        try:
            mod.unanswered_tool_calls_record = lambda history: fx.get("record") or ""
            return self._fn(fx.get("reason"), fx.get("message") or "", interactive=bool(fx.get("interactive")), history=fx.get("history") or [])
        finally:
            mod.unanswered_tool_calls_record = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
