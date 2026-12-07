"""twin for agent/chat_completion_helpers.py:__init__."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/chat_completion_helpers.py"
    PY_FN = "__init__"
    C_FN = "__init__"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        found = []
        for _name, _v in vars(self._mod).items():
            if isinstance(_v, type) and "__init__" in vars(_v) and _v.__module__ == "agent.chat_completion_helpers":
                found.append(_name)
        return ",".join(found[:1])

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
