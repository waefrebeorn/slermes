"""twin for agent/chat_completion_helpers.py:openai_codex_stale_timeout_floor."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/chat_completion_helpers.py"
    PY_FN = "openai_codex_stale_timeout_floor"
    C_FN = "openai_codex_stale_timeout_floor"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(int(fx.get("est_tokens") or 20000)))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
