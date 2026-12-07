"""twin for agent/lsp/client.py:fresh_pull."""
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
    PY_FN = "fresh_pull"
    C_FN = "fresh_pull"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cls = vars(self._mod).get("_DocState")
        if cls is None:
            return "noclass"
        obj = object.__new__(cls)
        obj.version = 2
        obj.pull_version = 2
        obj.push_version = 0
        return str(obj.fresh_pull())

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
