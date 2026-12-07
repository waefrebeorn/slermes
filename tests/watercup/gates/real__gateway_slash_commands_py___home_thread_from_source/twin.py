"""twin for gateway/slash_commands.py:_home_thread_from_source."""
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
    PY_MODULE = "gateway/slash_commands.py"
    PY_FN = "_home_thread_from_source"
    C_FN = "_home_thread_from_source"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        from gateway.config import Platform
        source = types.SimpleNamespace(thread_id="t9", platform=Platform.SLACK, message_id="m1")
        return "None" if self._fn(source) is None else str(self._fn(source))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
