"""twin for agent/lsp/protocol.py:encode_message."""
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
    PY_MODULE = "agent/lsp/protocol.py"
    PY_FN = "encode_message"
    C_FN = "encode_message"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return repr(self._fn(fx.get("obj") or {}))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
