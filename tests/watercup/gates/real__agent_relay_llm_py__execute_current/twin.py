"""twin for agent/relay_llm.py:execute_current."""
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
    PY_FN = "execute_current"
    C_FN = "execute_current"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            r = self._fn(fx.get("request") or {}, lambda req: "done", name="n", model_name="m")
            return str(r)[:40]
        except Exception as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
