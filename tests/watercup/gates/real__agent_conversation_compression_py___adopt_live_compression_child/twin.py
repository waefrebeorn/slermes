"""twin for agent/conversation_compression.py:_adopt_live_compression_child."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/conversation_compression.py"
    PY_FN = "_adopt_live_compression_child"
    C_FN = "_adopt_live_compression_child"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        class _Lineage:
            def tip(self, sid):
                return sid
        class _Sessions:
            def get(self, sid):
                return types.SimpleNamespace(ended_at=None, system_prompt="sp")
        store = types.SimpleNamespace(lineage=_Lineage(), sessions=_Sessions())
        agent = types.SimpleNamespace(session_id="root1")
        r = self._fn(agent, None, "root1", store)
        return "None" if r is None else "adopted"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
