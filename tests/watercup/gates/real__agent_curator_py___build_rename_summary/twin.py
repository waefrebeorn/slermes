"""twin for agent/curator.py:_build_rename_summary."""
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
    PY_MODULE = "agent/curator.py"
    PY_FN = "_build_rename_summary"
    C_FN = "_build_rename_summary"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            # Strengthened: the generated twin passed empty
            # inputs for every fixture. Pass fixture values.
            r = self._fn(before_names=set(fx.get("before_names") or []),
                         after_report=fx.get("after_report") or [],
                         tool_calls=fx.get("tool_calls") or [],
                         model_final=fx.get("model_final") or "")
            return r
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
