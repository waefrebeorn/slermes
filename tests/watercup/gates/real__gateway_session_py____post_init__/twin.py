"""twin for gateway/session.py:__post_init__."""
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
    PY_MODULE = "gateway/session.py"
    PY_FN = "__post_init__"
    C_FN = "__post_init__"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        src_cls = vars(self._mod).get("SessionSource")
        if src_cls is None:
            return "noclass"
        obj = object.__new__(src_cls)
        obj.scope_id = "s1"
        obj.guild_id = "g1"
        r = obj.__post_init__()
        return "returned" if r is None else "value"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
