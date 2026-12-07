"""twin for agent/lsp/client.py:_folder."""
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
    PY_MODULE = "agent/lsp/client.py"
    PY_FN = "_folder"
    C_FN = "_folder"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        target = Path(tempfile.mkdtemp()) / "proj"
        r = self._fn(str(target))
        return str(r.get("name")) if isinstance(r, dict) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
