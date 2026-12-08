"""twin for agent/tool_dispatch_helpers.py:_plan_tool_batch_segments."""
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
    PY_MODULE = "agent/tool_dispatch_helpers.py"
    PY_FN = "_plan_tool_batch_segments"
    C_FN = "_plan_tool_batch_segments"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        def _tc(nm):
            return types.SimpleNamespace(function=types.SimpleNamespace(name=nm, arguments="{}"))
        r = self._fn([_tc("clarify"), _tc("clarify")])
        return "%s:%d:%d" % (r[0][0], len(r), len(r[0][1]))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
