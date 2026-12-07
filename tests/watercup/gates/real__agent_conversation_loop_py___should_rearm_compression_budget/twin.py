"""twin for agent/conversation_loop.py:_should_rearm_compression_budget."""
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
    PY_FN = "_should_rearm_compression_budget"
    C_FN = "_should_rearm_compression_budget"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(int(fx.get("compression_attempts") or 1), completed_compaction_pending=bool(fx.get("completed_compaction_pending", True)), prompt_tokens=int(fx.get("prompt_tokens") or 10), threshold_tokens=int(fx.get("threshold_tokens") or 100)))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
