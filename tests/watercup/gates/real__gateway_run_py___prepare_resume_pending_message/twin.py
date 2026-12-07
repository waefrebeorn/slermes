"""twin for gateway/run.py:_prepare_resume_pending_message."""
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
    PY_FN = "_prepare_resume_pending_message"
    C_FN = "gw_prepare_resume_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod.build_resume_recovery_note
        try:
            mod.build_resume_recovery_note = lambda reason, message, interactive=True, history=(): fx.get("recovery") or ""
            r = self._fn(fx.get("reason"), fx.get("message"), interactive=True, history=())
            return r[0] + "|" + r[1]
        finally:
            mod.build_resume_recovery_note = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
