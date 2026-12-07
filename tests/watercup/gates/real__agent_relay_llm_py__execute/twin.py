"""twin for agent/relay_llm.py:execute."""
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
    PY_FN = "execute"
    C_FN = "execute"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        cls = vars(mod).get("_ManagedAttempt")
        saved_resolve = getattr(cls, "resolve", None) if cls is not None else None
        try:
            if cls is not None and saved_resolve is not None:
                cls.resolve = classmethod(lambda c, *a, **kw: None)
            r = self._fn(fx.get("request") or {}, lambda req: "done", name="n", model_name="m")
            return str(r)
        finally:
            if cls is not None and saved_resolve is not None:
                cls.resolve = saved_resolve

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
