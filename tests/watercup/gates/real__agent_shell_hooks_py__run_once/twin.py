"""twin for agent/shell_hooks.py:run_once."""
import contextlib
import io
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
    PY_MODULE = "agent/shell_hooks.py"
    PY_FN = "run_once"
    C_FN = "run_once"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        spec = types.SimpleNamespace(command=fx.get("command") or "", event=fx.get("event") or "pre_tool_call")
        try:
            r = self._fn(spec, fx.get("kwargs") or {})
            return "count:%d" % len(r) if isinstance(r, dict) else str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
