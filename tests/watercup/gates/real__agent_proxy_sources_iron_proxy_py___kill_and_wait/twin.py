"""twin for agent/proxy_sources/iron_proxy.py:_kill_and_wait."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/proxy_sources/iron_proxy.py"
    PY_FN = "_kill_and_wait"
    C_FN = "_kill_and_wait"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        calls = []
        class _Proc:
            def terminate(self):
                calls.append("term")
            def wait(self, timeout=None):
                calls.append("wait")
                return 0
            def kill(self):
                calls.append("kill")
        r = self._fn(_Proc())
        return "|".join(calls)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
