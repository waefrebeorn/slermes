"""twin for agent/anthropic_message_convert.py:_fix_blank_text_blocks_in_list."""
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
    PY_MODULE = "agent/anthropic_message_convert.py"
    PY_FN = "_fix_blank_text_blocks_in_list"
    C_FN = "_fix_blank_text_blocks_in_list"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            r = self._fn(fx.get("blocks") or [], placeholder_text=fx.get("placeholder") or "x", msg_index=0, role="user", location="t")
            return "count:%d" % len(r) if isinstance(r, list) else str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
