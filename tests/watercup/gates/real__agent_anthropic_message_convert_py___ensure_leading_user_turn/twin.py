"""twin for agent/anthropic_message_convert.py:_ensure_leading_user_turn."""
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
    PY_FN = "_ensure_leading_user_turn"
    C_FN = "_ensure_leading_user_turn"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        result = fx.get("result") or []
        try:
            r = self._fn(result)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__
        if r is not None:
            return "value"
        # The function's whole effect is in-place mutation; render the
        # mutated shape so the gate measures it. (Previously every
        # non-raising input returned "returned" and the mutation was
        # invisible to the gate.)
        roles = []
        for m in result:
            roles.append(str(m.get("role") or "") if isinstance(m, dict) else "?")
        ft = "-"
        if result and isinstance(result[0], dict):
            c = result[0].get("content")
            if isinstance(c, list) and c and isinstance(c[0], dict) and isinstance(c[0].get("text"), str):
                ft = c[0]["text"]
        return "n=%d roles=%s ft=%s" % (len(result), ",".join(roles), ft)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
