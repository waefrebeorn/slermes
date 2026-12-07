"""twin for agent/auxiliary_client.py:_acreate_with_stream."""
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
    PY_FN = "_acreate_with_stream"
    C_FN = "_acreate_with_stream"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_plan = getattr(mod, "_stream_request_plan", None)
        class _Completions:
            async def create(self, **kw):
                return types.SimpleNamespace(choices=["done"], _sentinel="resp")
        client = types.SimpleNamespace(chat=types.SimpleNamespace(completions=_Completions()), base_url="")
        try:
            if saved_plan is not None:
                mod._stream_request_plan = lambda kwargs, client=None: (dict(kwargs), "m", 60.0)
            import asyncio as _aio
            r = _aio.run(mod._acreate_with_stream(client, {"model": "m"}))
            return str(getattr(r, "_sentinel", type(r).__name__))
        finally:
            if saved_plan is not None:
                mod._stream_request_plan = saved_plan

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
