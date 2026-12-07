"""twin for tools/mcp/oauth.py:mark_cimd_rejected."""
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
    PY_MODULE = "tools/mcp/oauth.py"
    PY_FN = "mark_cimd_rejected"
    C_FN = "mark_cimd_rejected"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "mark_cimd_rejected" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._hermes_home = Path(tempfile.mkdtemp())
        obj._server_name = "srv"
        marker = Path(tempfile.mkdtemp()) / "rejected"
        obj._cimd_rejected_path = lambda: marker
        obj.mark_cimd_rejected()
        return str(marker.exists())

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
