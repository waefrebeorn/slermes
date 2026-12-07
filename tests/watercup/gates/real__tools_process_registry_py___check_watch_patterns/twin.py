"""twin for tools/process_registry.py:_check_watch_patterns."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/process_registry.py"
    PY_FN = "_check_watch_patterns"
    C_FN = "_check_watch_patterns"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cls = vars(self._mod)["ProcessRegistry"]
        obj = object.__new__(cls)
        session = types.SimpleNamespace(watch_patterns=[], _watch_disabled=False, exited=False)
        r = obj._check_watch_patterns(session, fx.get("new_text") or "hello")
        return "returned" if r is None else "value"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
