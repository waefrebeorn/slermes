"""twin for agent/auxiliary_client.py:_relay_auxiliary_call_async."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_relay_auxiliary_call_async"
    C_FN = "_relay_auxiliary_call_async"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        async def _cb(x):
            return x + 1
        wrapped = self._fn(_cb)
        import asyncio as _aio
        return str(_aio.run(wrapped(41)))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
