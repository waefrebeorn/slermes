"""twin for agent/message_sanitization.py:apply_reasoning_content_policy."""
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
    PY_MODULE = "agent/message_sanitization.py"
    PY_FN = "apply_reasoning_content_policy"
    C_FN = "apply_reasoning_content_policy"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        src = {"role": "assistant", "reasoning_content": "think"}
        api = {"role": "assistant"}
        self._fn(src, api, True, frozenset({"reasoning_content"}))
        return str(api.get("reasoning_content"))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
