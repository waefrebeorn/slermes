"""twin for agent/process_bootstrap.py:_load_openai_cls."""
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
    C_FN = "_load_openai_cls"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_OPENAI_CLS_CACHE", None)
        class _Sentinel:
            pass
        try:
            mod._OPENAI_CLS_CACHE = _Sentinel
            r = self._fn()
            return "value:%s" % type(r).__name__
        finally:
            mod._OPENAI_CLS_CACHE = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
