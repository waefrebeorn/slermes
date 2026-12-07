"""twin for agent/agent_runtime_helpers.py:consume_pending_sanitizer_heal_notice."""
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
    PY_FN = "consume_pending_sanitizer_heal_notice"
    C_FN = "consume_pending_sanitizer_heal_notice"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_notices = getattr(mod, "_empty_heal_pending_notice", None)
        saved_sid = getattr(mod, "_session_id_for_heal_log", None)
        snapshot = dict(saved_notices) if isinstance(saved_notices, dict) else None
        try:
            if isinstance(saved_notices, dict):
                saved_notices["-"] = fx.get("notice") or "notice-text"
            if saved_sid is not None:
                mod._session_id_for_heal_log = lambda: ""
            return str(self._fn())
        finally:
            if isinstance(saved_notices, dict) and snapshot is not None:
                saved_notices.clear()
                saved_notices.update(snapshot)
            if saved_sid is not None:
                mod._session_id_for_heal_log = saved_sid

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
