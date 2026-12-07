"""twin for agent/context_compressor.py:_build_verbatim_user_section."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "_build_verbatim_user_section"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        msgs = []
        for i, m in enumerate(fx.get("messages") or []):
            mm = dict(m)
            mm["_i"] = i
            msgs.append(mm)
        flags = list(fx.get("synthetic_flags") or [])
        saved = mod._synthetic_user_row
        try:
            mod._synthetic_user_row = lambda content: bool(flags[[m.get("_i") for m in msgs if isinstance(m.get("content"), str) and m.get("content") == content][0]]) if any(isinstance(m.get("content"), str) and m.get("content") == content for m in msgs) else (not content or not str(content).strip())
            return self._fn(msgs)
        finally:
            mod._synthetic_user_row = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
