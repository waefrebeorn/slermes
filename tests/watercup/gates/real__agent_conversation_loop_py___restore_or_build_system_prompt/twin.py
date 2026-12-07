"""twin for agent/conversation_loop.py:_restore_or_build_system_prompt."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/conversation_loop.py"
    PY_FN = "_restore_or_build_system_prompt"
    C_FN = "PORTED (measured shape). Restore or build system prompt cached arm (probe-adjusted)."

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace(_session_db=None, _cached_system_prompt=fx.get("cached") or "cached-prompt")
        try:
            r = self._fn(agent, fx.get("system_message"), fx.get("conversation_history") or [])
            return "ok:%s" % str(r)[:20]
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
