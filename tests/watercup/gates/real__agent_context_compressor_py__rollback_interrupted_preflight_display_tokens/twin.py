"""twin for agent/context_compressor.py:rollback_interrupted_preflight_display_tokens."""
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
    PY_FN = "rollback_interrupted_preflight_display_tokens"
    C_FN = "rollback_interrupted_preflight_display_tokens"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        obj = object.__new__(mod.ContextCompressor)
        obj.awaiting_real_usage_after_compression = bool(fx.get("awaiting"))
        obj.last_prompt_tokens = fx.get("last")
        obj.rollback_interrupted_preflight_display_tokens(int(fx.get("snapshot") or 0))
        return str(obj.last_prompt_tokens)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
