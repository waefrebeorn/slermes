"""twin for agent/moa_loop.py:aggregate_moa_context."""
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/moa_loop.py"
    PY_FN = "aggregate_moa_context"
    C_FN = "aggregate_moa_context"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            r = self._fn(user_prompt=fx.get("user_prompt") or "u", api_messages=fx.get("api_messages") or [], reference_models=[], aggregator=fx.get("aggregator") or {})
            return "value:%s" % str(r)[:40]
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
