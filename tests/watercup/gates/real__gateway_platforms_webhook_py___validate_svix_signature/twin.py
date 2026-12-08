"""twin for gateway/platforms/webhook.py:_validate_svix_signature."""
import asyncio
import json
import os
import sys
import tempfile
import threading
import types
from collections import deque
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/webhook.py"
    PY_FN = "_validate_svix_signature"
    C_FN = "_validate_svix_signature"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(b"", "", "", "", ""))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
