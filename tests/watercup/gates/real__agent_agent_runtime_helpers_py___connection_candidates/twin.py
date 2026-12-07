"""twin for agent/agent_runtime_helpers.py:_connection_candidates."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/agent_runtime_helpers.py"
    PY_FN = "_connection_candidates"
    C_FN = "_connection_candidates"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        inner = types.SimpleNamespace(name="inner")
        outer = types.SimpleNamespace(name="outer", _connection=inner)
        r = list(self._fn(outer))
        return "count:%d" % len(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
