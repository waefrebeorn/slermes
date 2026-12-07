"""twin for agent/anthropic_credentials.py:_resolve_claude_code_token_from_credentials."""
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/anthropic_credentials.py"
    PY_FN = "_resolve_claude_code_token_from_credentials"
    C_FN = "_resolve_claude_code_token_from_credentials"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "read_claude_code_credentials", None)
        try:
            if saved is not None:
                mod.read_claude_code_credentials = lambda: None
            return "None" if self._fn() is None else "value"
        finally:
            if saved is not None:
                mod.read_claude_code_credentials = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
