"""twin for agent/relay_llm.py:finalize."""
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
    PY_FN = "finalize"
    C_FN = "finalize"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("AnthropicStreamAccumulator")
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._message = {}
        obj._blocks = {}
        r = obj.finalize()
        return "count:%d" % len(r) if isinstance(r, dict) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
