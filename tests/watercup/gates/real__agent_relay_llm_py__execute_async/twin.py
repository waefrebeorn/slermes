"""twin for agent/relay_llm.py:execute_async."""
import asyncio
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/relay_llm.py"
    PY_FN = "execute_async"
    C_FN = "execute_async"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        cls = vars(mod).get("_ManagedAttempt")
        saved_resolve = getattr(cls, "resolve", None) if cls is not None else None
        async def _cb(req):
            return "done"
        try:
            if cls is not None and saved_resolve is not None:
                cls.resolve = classmethod(lambda c, *a, **kw: None)
            r = asyncio.run(self._fn(fx.get("request") or {}, _cb, name="n", model_name="m"))
            return str(r)
        finally:
            if cls is not None and saved_resolve is not None:
                cls.resolve = saved_resolve

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
