"""twin for agent/message_sanitization.py:_sanitize_messages_surrogates."""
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
    PY_FN = "_sanitize_messages_surrogates"
    C_FN = "_sanitize_messages_surrogates"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        msgs = [{"role": "user", "content": "a" + chr(0xD800) + "b"}]
        r = self._fn(msgs)
        return "%s:%s" % (r, msgs[0]["content"])


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
