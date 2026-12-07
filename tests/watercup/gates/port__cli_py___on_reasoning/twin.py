"""twin for cli.py:_on_reasoning."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "cli.py"
    PY_FN = "_on_reasoning"
    C_FN = "_on_reasoning"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_on_reasoning" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        calls = []
        obj = object.__new__(owner_cls)
        obj._reasoning_preview_buf = ""
        obj._flush_reasoning_preview = lambda force=False: calls.append(force)
        obj._on_reasoning(fx.get("reasoning_text") or "think")
        return "%s|%d" % (obj._reasoning_preview_buf, len(calls))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
