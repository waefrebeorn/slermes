"""twin for gateway/relay/ws_transport.py:_render_relay_context."""
import asyncio
import contextlib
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
    PY_MODULE = "gateway/relay/ws_transport.py"
    PY_FN = "_render_relay_context"
    C_FN = "_render_relay_context"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return "None" if self._fn(fx.get("context") or "nope") is None else "value"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
