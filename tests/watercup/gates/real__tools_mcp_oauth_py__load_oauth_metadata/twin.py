"""twin for tools/mcp/oauth.py:load_oauth_metadata."""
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
    PY_FN = "load_oauth_metadata"
    C_FN = "load_oauth_metadata"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "load_oauth_metadata" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._hermes_home = Path(tempfile.mkdtemp())
        obj._server_name = "srv"
        obj._load_model = lambda *a, **kw: None
        r = obj.load_oauth_metadata()
        return "None" if r is None else "value"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
