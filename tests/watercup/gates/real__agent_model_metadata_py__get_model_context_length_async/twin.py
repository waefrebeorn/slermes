"""twin for agent/model_metadata.py:get_model_context_length_async."""
import asyncio
import json
import os
import sys
import tempfile
import threading
import time
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "get_model_context_length_async"
    C_FN = "get_model_context_length_async"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            r = asyncio.run(self._fn(fx.get("model") or "m", config_context_length=fx.get("config") or 12345))
            return str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
