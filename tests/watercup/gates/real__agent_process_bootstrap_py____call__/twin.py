"""twin for agent/process_bootstrap.py:__call__."""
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
    PY_MODULE = "agent/process_bootstrap.py"
    PY_FN = "_load_openai_cls"
    C_FN = "__call__"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("_OpenAIProxy")
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        mod = self._mod
        saved = getattr(mod, "_load_openai_cls", None)
        class _Fake:
            def __init__(self, *a, **kw):
                self.args = a
        try:
            if saved is not None:
                mod._load_openai_cls = lambda: _Fake
            try:
                r = obj()
                return "value:%s" % type(r).__name__
            except Exception as exc:
                return "exc:%s" % type(exc).__name__
        finally:
            if saved is not None:
                mod._load_openai_cls = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
