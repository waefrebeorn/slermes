"""twin for agent/conversation_compression.py:_emit_compaction_done."""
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
    PY_FN = "_emit_compaction_done"
    C_FN = "_emit_compaction_done"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        calls = []
        agent = types.SimpleNamespace(status_callback=(lambda *a: calls.append(a[0])) if fx.get("has_callback") else None)
        self._fn(agent)
        return calls[0] if calls else "silent"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
