"""twin for agent/chat_completion_helpers.py:_ra."""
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
    PY_FN = "_ra"
    C_FN = "_ra"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("run_agent")
        stub.marker = "ra-stub"
        saved_ra = sys.modules.get("run_agent")
        try:
            sys.modules["run_agent"] = stub
            r = self._fn()
            return "same" if r is stub else "other"
        finally:
            if saved_ra is None:
                sys.modules.pop("run_agent", None)
            else:
                sys.modules["run_agent"] = saved_ra

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
