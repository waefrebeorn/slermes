"""twin for agent/relay_runtime.py:_resolve_plugin_awaitable."""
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
    PY_FN = "_resolve_plugin_awaitable"
    C_FN = "_resolve_plugin_awaitable"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        if fx.get("awaitable"):
            async def _coro():
                return 7
            return str(self._fn(_coro()))
        return str(self._fn(fx.get("value")))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
