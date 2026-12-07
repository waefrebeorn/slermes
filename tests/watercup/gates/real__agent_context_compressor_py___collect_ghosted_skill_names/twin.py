"""twin for agent/context_compressor.py:_collect_ghosted_skill_names."""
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
    PY_FN = "_collect_ghosted_skill_names"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod.skill_view_names_by_call_id
        try:
            mod.skill_view_names_by_call_id = lambda turns: dict(fx.get("call_id_to_skill") or {})
            r = self._fn(fx.get("turns") or [])
            return ", ".join(r) if r else "none"
        finally:
            mod.skill_view_names_by_call_id = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
