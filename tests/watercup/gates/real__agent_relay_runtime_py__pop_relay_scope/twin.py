"""twin for agent/relay_runtime.py:pop_relay_scope."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/relay_runtime.py"
    PY_FN = "pop_relay_scope"
    C_FN = "pop_relay_scope"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        calls = []
        def _pop(handle):
            calls.append(handle)
            return "popped"
        relay = types.SimpleNamespace(scope=types.SimpleNamespace(pop=_pop))
        r = self._fn(relay, "handle1", output={"a": 1}, metadata={"m": 1})
        return "%s|%s" % (r, calls[0] if calls else "none")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
