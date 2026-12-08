"""twin for agent/message_sanitization.py:_strip_images_from_messages."""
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
    PY_FN = "_strip_images_from_messages"
    C_FN = "_strip_images_from_messages"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        msgs = [{"role": "user", "content": [{"type": "text", "text": "hi"}, {"type": "image_url", "image_url": {"url": "x"}}]}]
        r = self._fn(msgs)
        return "%s:%d:%s" % (r, len(msgs[0]["content"]), msgs[0]["content"][0]["type"])


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
