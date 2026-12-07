"""twin for hermes_cli/model_switch.py:error_messages."""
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
    PY_FN = "error_messages"
    C_FN = "error_messages"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        req = self._mod.parse_model_switch_args(fx.get("raw") or "m --once --global")
        try:
            r = req.error_messages()
            return "count:%d" % len(r) if isinstance(r, list) else str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
