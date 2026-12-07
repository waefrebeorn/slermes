"""twin for hermes_cli/model_switch.py:resolve_display_context_length_async."""
import asyncio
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
    PY_MODULE = "hermes_cli/model_switch.py"
    PY_FN = "resolve_display_context_length_async"
    C_FN = "resolve_display_context_length_async"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            r = asyncio.run(self._fn(fx.get("model") or "m", fx.get("provider") or "custom"))
            return "None" if r is None else str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
