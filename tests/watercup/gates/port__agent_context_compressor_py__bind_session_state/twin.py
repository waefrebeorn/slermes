"""twin for agent/context_compressor.py:bind_session_state."""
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
    PY_FN = "bind_session_state"
    C_FN = "bind_session_state"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        obj = object.__new__(mod.ContextCompressor)
        calls = []
        class _Prep:
            def discard(self, why):
                calls.append(why)
        obj.prepared_compaction = _Prep()
        obj._session_id = fx.get("old_id") or "old"
        obj._session_db = None
        obj._persistence = None
        obj._summary_failure_cooldown_until = 123.0
        obj.bind_session_state(None, fx.get("new_id") or "new")
        return "%s|%s" % ("discarded" if calls else "kept", obj._session_id)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
