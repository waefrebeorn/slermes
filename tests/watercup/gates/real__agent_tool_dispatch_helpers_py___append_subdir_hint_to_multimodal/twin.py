"""twin for agent/tool_dispatch_helpers.py:_append_subdir_hint_to_multimodal."""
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
    PY_MODULE = "agent/tool_dispatch_helpers.py"
    PY_FN = "_append_subdir_hint_to_multimodal"
    C_FN = "_append_subdir_hint_to_multimodal"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        value = {"_multimodal": True, "content": [{"type": "text", "text": "hi"}], "text_summary": "hi"}
        r = self._fn(value, " [sub]")
        return "%s:%s:%s" % (r, value["content"][0]["text"], value.get("text_summary"))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
