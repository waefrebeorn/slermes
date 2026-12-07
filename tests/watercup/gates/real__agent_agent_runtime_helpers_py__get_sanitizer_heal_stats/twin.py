"""twin for agent/agent_runtime_helpers.py:get_sanitizer_heal_stats."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/agent_runtime_helpers.py"
    PY_FN = "get_sanitizer_heal_stats"
    C_FN = "get_sanitizer_heal_stats"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_state = getattr(mod, "_empty_heal_log_state", None)
        saved_notified = getattr(mod, "_empty_heal_user_notified", None)
        snap_state = dict(saved_state) if isinstance(saved_state, dict) else None
        snap_notified = set(saved_notified) if isinstance(saved_notified, set) else None
        try:
            if isinstance(saved_state, dict):
                saved_state.clear()
                saved_state["s1"] = {"count": 2}
            if isinstance(saved_notified, set):
                saved_notified.clear()
            r = self._fn()
            entry = r.get("s1") if isinstance(r, dict) else {}
            return "s1:%s:%s" % (entry.get("heal_events"), entry.get("escalated"))
        finally:
            if isinstance(saved_state, dict) and snap_state is not None:
                saved_state.clear()
                saved_state.update(snap_state)
            if isinstance(saved_notified, set) and snap_notified is not None:
                saved_notified.clear()
                saved_notified.update(snap_notified)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
