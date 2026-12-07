"""twin for agent/relay_runtime.py:run_in_session_async."""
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
    PY_FN = "run_in_session_async"
    C_FN = "run_in_session_async"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "run_in_session_async" in vars(_v):
                _f = vars(_v)["run_in_session_async"]
                if getattr(_f, "__code__", None) is not None:
                    owner_cls = _v
                    break
        import contextlib as _cl, contextvars as _cv
        obj = object.__new__(owner_cls)
        obj._operation = lambda: _cl.nullcontext()
        obj._session_context = lambda session, allow_closing=False: _cv.copy_context()
        obj.relay = types.SimpleNamespace(get_scope_stack=lambda: None)
        async def _cb(x):
            return x + 1
        import asyncio as _aio
        r = _aio.run(obj.run_in_session_async(types.SimpleNamespace(), _cb, 41))
        return str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
