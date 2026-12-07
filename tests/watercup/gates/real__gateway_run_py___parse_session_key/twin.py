"""twin for gateway/run.py:_parse_session_key."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/run.py"
    PY_FN = "_parse_session_key"
    C_FN = "gw_parse_session_key_full"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(fx.get("key") or "")
        if r is None:
            return "none"
        return "|".join([r.get("platform") or "", r.get("chat_type") or "", r.get("chat_id") or "", r.get("profile") or "", r.get("thread_id") or ""])

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
