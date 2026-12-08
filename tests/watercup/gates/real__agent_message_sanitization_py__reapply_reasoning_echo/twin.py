"""twin for agent/message_sanitization.py:reapply_reasoning_echo."""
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
    PY_FN = "reapply_reasoning_echo"
    C_FN = "reapply_reasoning_echo"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        msgs = [{"role": "assistant", "reasoning_content": "t"}]
        r = self._fn(msgs, False, frozenset())
        return "%s:%s" % (r, msgs[0].get("reasoning_content"))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
